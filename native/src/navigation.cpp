#include "mo2/ai/navigation.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <utility>

namespace mo2::ai {
namespace {
float heuristic(GridCell a, GridCell b, bool diagonal) {
    const float dx=static_cast<float>(std::abs(a.x-b.x));
    const float dy=static_cast<float>(std::abs(a.y-b.y));
    return diagonal ? std::max(dx,dy)+(1.41421356F-1.0F)*std::min(dx,dy) : dx+dy;
}
Vec3 clamp_length(Vec3 value, float maximum) {
    const float length=value.length();
    return length>maximum && length>0.0F ? value*(maximum/length) : value;
}
}
NavigationGrid::NavigationGrid(int width,int height,float cell_size)
    : width_(width),height_(height),cell_size_(cell_size) {
    if(width>0 && height>0 && width<=10000 && height<=10000 && cell_size>0.0F &&
       std::isfinite(cell_size) && static_cast<std::uint64_t>(width)*static_cast<std::uint64_t>(height)<=10000000ULL)
        walkable_.assign(static_cast<std::size_t>(width)*static_cast<std::size_t>(height),true);
}
bool NavigationGrid::valid() const noexcept { return !walkable_.empty(); }
bool NavigationGrid::contains(GridCell c) const noexcept { return c.x>=0&&c.y>=0&&c.x<width_&&c.y<height_; }
std::size_t NavigationGrid::index(GridCell c) const noexcept { return static_cast<std::size_t>(c.y)*static_cast<std::size_t>(width_)+static_cast<std::size_t>(c.x); }
bool NavigationGrid::set_walkable(GridCell c,bool value) noexcept { if(!valid()||!contains(c))return false; walkable_[index(c)]=value; return true; }
bool NavigationGrid::walkable(GridCell c) const noexcept { return valid()&&contains(c)&&walkable_[index(c)]; }
std::vector<GridCell> NavigationGrid::find_path(GridCell start,GridCell goal,bool diagonal) const {
    if(!walkable(start)||!walkable(goal)) return {};
    struct Entry { float f; float g; GridCell cell; };
    struct Greater { bool operator()(const Entry&a,const Entry&b)const{return a.f>b.f;} };
    const auto count=walkable_.size();
    std::vector<float> costs(count,std::numeric_limits<float>::infinity());
    std::vector<std::size_t> parent(count,count);
    std::vector<bool> closed(count,false);
    std::priority_queue<Entry,std::vector<Entry>,Greater> open;
    costs[index(start)]=0.0F; open.push({heuristic(start,goal,diagonal),0.0F,start});
    const GridCell offsets[]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    while(!open.empty()) {
        const auto current=open.top(); open.pop();
        const auto ci=index(current.cell);
        if(closed[ci]) continue;
        closed[ci]=true;
        if(current.cell==goal) {
            std::vector<GridCell> path;
            for(std::size_t at=ci;at<count;at=parent[at]) {
                path.push_back({static_cast<int>(at%static_cast<std::size_t>(width_)),static_cast<int>(at/static_cast<std::size_t>(width_))});
                if(at==index(start)) break;
            }
            std::reverse(path.begin(),path.end()); return path;
        }
        for(int i=0;i<(diagonal?8:4);++i) {
            GridCell next{current.cell.x+offsets[i].x,current.cell.y+offsets[i].y};
            if(!walkable(next)) continue;
            if(i>=4 && (!walkable({current.cell.x+offsets[i].x,current.cell.y}) ||
                        !walkable({current.cell.x,current.cell.y+offsets[i].y}))) continue;
            const auto ni=index(next);
            const float step=i>=4?1.41421356F:1.0F;
            const float candidate=costs[ci]+step;
            if(candidate<costs[ni]) {
                costs[ni]=candidate; parent[ni]=ci;
                open.push({candidate+heuristic(next,goal,diagonal),candidate,next});
            }
        }
    }
    return {};
}
Vec3 seek(const SteeringAgent&a,const Vec3&t) noexcept {
    const Vec3 desired=(t-a.position).normalized()*std::max(0.0F,a.max_speed);
    return clamp_length(desired-a.velocity,std::max(0.0F,a.max_acceleration));
}
Vec3 flee(const SteeringAgent&a,const Vec3&t) noexcept {
    const Vec3 desired=(a.position-t).normalized()*std::max(0.0F,a.max_speed);
    return clamp_length(desired-a.velocity,std::max(0.0F,a.max_acceleration));
}
Vec3 arrive(const SteeringAgent&a,const Vec3&t) noexcept {
    const Vec3 offset=t-a.position; const float distance=offset.length();
    if(distance<=std::max(0.0F,a.arrival_radius)) return clamp_length(a.velocity*-1.0F,std::max(0.0F,a.max_acceleration));
    const float speed=std::max(0.0F,a.max_speed)*std::min(1.0F,distance/std::max(a.arrival_radius,0.0001F));
    return clamp_length(offset.normalized()*speed-a.velocity,std::max(0.0F,a.max_acceleration));
}
void integrate(SteeringAgent&a,const Vec3&s,float dt) noexcept {
    if(!std::isfinite(dt)||dt<=0.0F)return;
    a.velocity=clamp_length(a.velocity+clamp_length(s,std::max(0.0F,a.max_acceleration))*dt,std::max(0.0F,a.max_speed));
    a.position=a.position+a.velocity*dt;
}
NodeStatus Action::tick(float dt) { return callback_?callback_(dt):NodeStatus::Failure; }
void Composite::add(std::function<NodeStatus(float)> child) { if(child)children_.push_back(std::move(child)); }
NodeStatus Composite::tick(float dt) {
    if(children_.empty()) return kind_==Kind::Sequence?NodeStatus::Success:NodeStatus::Failure;
    while(cursor_<children_.size()) {
        const auto status=children_[cursor_](dt);
        if(status==NodeStatus::Running)return status;
        if(kind_==Kind::Sequence && status==NodeStatus::Failure){cursor_=0;return status;}
        if(kind_==Kind::Selector && status==NodeStatus::Success){cursor_=0;return status;}
        ++cursor_;
    }
    cursor_=0;
    return kind_==Kind::Sequence?NodeStatus::Success:NodeStatus::Failure;
}
} // namespace mo2::ai
