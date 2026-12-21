#include "mo2/ai/nav_mesh.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <unordered_map>
#include <utility>
namespace mo2::ai {
namespace {
struct EdgeKey { std::uint32_t a{},b{}; bool operator==(const EdgeKey&) const=default; };
struct EdgeHash { std::size_t operator()(const EdgeKey&e)const noexcept { const auto h=std::hash<std::uint32_t>{}(e.a); return h^(std::hash<std::uint32_t>{}(e.b)+0x9e3779b9U+(h<<6U)+(h>>2U)); } };
EdgeKey key(std::uint32_t a,std::uint32_t b) noexcept { return a<b?EdgeKey{a,b}:EdgeKey{b,a}; }
Vec3 closest(const Vec3&p,const Vec3&a,const Vec3&b,const Vec3&c) noexcept {
 const Vec3 ab=b-a,ac=c-a,ap=p-a; const float d1=Vec3::dot(ab,ap),d2=Vec3::dot(ac,ap);
 if(d1<=0&&d2<=0)return a;
 const Vec3 bp=p-b; const float d3=Vec3::dot(ab,bp),d4=Vec3::dot(ac,bp);
 if(d3>=0&&d4<=d3)return b;
 const float vc=d1*d4-d3*d2;
 if(vc<=0&&d1>=0&&d3<=0)return a+ab*(d1/(d1-d3));
 const Vec3 cp=p-c; const float d5=Vec3::dot(ab,cp),d6=Vec3::dot(ac,cp);
 if(d6>=0&&d5<=d6)return c;
 const float vb=d5*d2-d1*d6;
 if(vb<=0&&d2>=0&&d6<=0)return a+ac*(d2/(d2-d6));
 const float va=d3*d6-d5*d4;
 if(va<=0&&(d4-d3)>=0&&(d5-d6)>=0)return b+(c-b)*((d4-d3)/((d4-d3)+(d5-d6)));
 const float inv=1.0F/(va+vb+vc); return a+ab*(vb*inv)+ac*(vc*inv);
}
bool finite_vec(const Vec3&v) noexcept { return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z); }
}
bool is_valid_nav_mesh_settings(const NavMeshSettings&s) noexcept {
 return std::isfinite(s.maximum_slope_degrees)&&s.maximum_slope_degrees>=0&&s.maximum_slope_degrees<=90&&std::isfinite(s.maximum_step_height)&&s.maximum_step_height>=0&&s.maximum_step_height<=10000;
}
bool NavMesh::build(const TerrainData&t,const NavMeshSettings&s) {
 if(!is_valid_terrain(t)||!is_valid_nav_mesh_settings(s))return false;
 std::vector<Vec3> verts; verts.reserve(static_cast<std::size_t>(t.width)*t.depth);
 for(std::uint32_t z=0;z<t.depth;++z)for(std::uint32_t x=0;x<t.width;++x)
  verts.push_back({static_cast<float>(x)*t.cell_size,t.heights[static_cast<std::size_t>(z)*t.width+x],static_cast<float>(z)*t.cell_size});
 std::vector<NavPolygon> polys;
 const float min_up=std::cos(radians(s.maximum_slope_degrees));
 auto id=[&](std::uint32_t x,std::uint32_t z){return z*t.width+x;};
 for(std::uint32_t z=0;z+1<t.depth;++z)for(std::uint32_t x=0;x+1<t.width;++x){
  const std::uint32_t a=id(x,z),b=id(x+1,z),c=id(x,z+1),d=id(x+1,z+1);
  const std::uint32_t tris[2][3]={{a,c,b},{b,c,d}};
  for(const auto&tri:tris){
   const Vec3&p0=verts[tri[0]];const Vec3&p1=verts[tri[1]];const Vec3&p2=verts[tri[2]];
   Vec3 n=Vec3::cross(p1-p0,p2-p0).normalized();if(n.y<0)n=n*-1.0F;
   if(n.y+1e-6F<min_up)continue;
   NavPolygon p;for(int k=0;k<3;++k)p.vertices[k]=tri[k];p.center=(p0+p1+p2)/3.0F;p.normal=n;polys.push_back(std::move(p));
  }
 }
 std::unordered_map<EdgeKey,std::vector<std::uint32_t>,EdgeHash> edges;
 for(std::uint32_t i=0;i<polys.size();++i)for(int e=0;e<3;++e)edges[key(polys[i].vertices[e],polys[i].vertices[(e+1)%3])].push_back(i);
 for(const auto&item:edges){const auto&o=item.second;if(o.size()!=2)continue;
  const Vec3&a=verts[item.first.a];const Vec3&b=verts[item.first.b];
  if(std::fabs(a.y-b.y)>s.maximum_step_height)continue;
  polys[o[0]].neighbors.push_back(o[1]);polys[o[1]].neighbors.push_back(o[0]);
 }
 vertices_=std::move(verts);polygons_=std::move(polys);return true;
}
void NavMesh::clear()noexcept{polygons_.clear();vertices_.clear();}
bool NavMesh::empty()const noexcept{return polygons_.empty();}
std::size_t NavMesh::polygon_count()const noexcept{return polygons_.size();}
const std::vector<Vec3>&NavMesh::vertices()const noexcept{return vertices_;}
const std::vector<NavPolygon>&NavMesh::polygons()const noexcept{return polygons_;}
bool NavMesh::project_point(const Vec3&p,Vec3&out,float max_distance)const noexcept{
 if(!finite_vec(p)||!std::isfinite(max_distance)||max_distance<0||polygons_.empty())return false;
 float best=max_distance*max_distance;bool found=false;Vec3 candidate{};
 for(const auto&poly:polygons_){const Vec3 q=closest(p,vertices_[poly.vertices[0]],vertices_[poly.vertices[1]],vertices_[poly.vertices[2]]);const float d=(q-p).length();if(d*d<=best){best=d*d;candidate=q;found=true;}}
 if(found) out=candidate;
 return found;
}
std::vector<Vec3> NavMesh::find_path(const Vec3&start,const Vec3&goal,float projection_distance)const{
 Vec3 a{},b{};if(!project_point(start,a,projection_distance)||!project_point(goal,b,projection_distance))return{};
 auto nearest=[&](const Vec3&p){std::uint32_t bi=0;float best=std::numeric_limits<float>::infinity();for(std::uint32_t i=0;i<polygons_.size();++i){const auto&v=polygons_[i].vertices;const float d=(closest(p,vertices_[v[0]],vertices_[v[1]],vertices_[v[2]])-p).length();if(d<best){best=d;bi=i;}}return bi;};
 const auto source=nearest(a),target=nearest(b);if(source==target)return{a,b};
 struct Entry{float score;std::uint32_t id;};struct Greater{bool operator()(const Entry&x,const Entry&y)const{return x.score>y.score;}};
 const float inf=std::numeric_limits<float>::infinity();std::vector<float>cost(polygons_.size(),inf);std::vector<std::uint32_t>parent(polygons_.size(),std::numeric_limits<std::uint32_t>::max());std::vector<bool>closed(polygons_.size(),false);std::priority_queue<Entry,std::vector<Entry>,Greater>open;
 cost[source]=0;open.push({(polygons_[source].center-polygons_[target].center).length(),source});
 while(!open.empty()){auto cur=open.top();open.pop();if(closed[cur.id])continue;closed[cur.id]=true;if(cur.id==target)break;
  for(auto n:polygons_[cur.id].neighbors){if(n>=polygons_.size()||closed[n])continue;const float g=cost[cur.id]+(polygons_[cur.id].center-polygons_[n].center).length();if(g<cost[n]){cost[n]=g;parent[n]=cur.id;open.push({g+(polygons_[n].center-polygons_[target].center).length(),n});}}
 }
 if(!closed[target]) return {};
 std::vector<std::uint32_t>corridor;for(auto at=target;;at=parent[at]){corridor.push_back(at);if(at==source)break;if(parent[at]==UINT32_MAX)return{};}std::reverse(corridor.begin(),corridor.end());
 std::vector<Vec3>path;path.reserve(corridor.size()+2);path.push_back(a);for(std::size_t i=1;i+1<corridor.size();++i)path.push_back(polygons_[corridor[i]].center);path.push_back(b);return path;
}
} // namespace mo2::ai
