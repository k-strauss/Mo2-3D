#include "mo2/animation/skeletal_animation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_set>

namespace mo2 {
namespace {
constexpr float epsilon = 1.0e-6F;

Mat4 rotation_matrix(const Quaternion& input) noexcept {
    const Quaternion q = input.normalized();
    const float xx=q.x*q.x, yy=q.y*q.y, zz=q.z*q.z;
    const float xy=q.x*q.y, xz=q.x*q.z, yz=q.y*q.z;
    const float wx=q.w*q.x, wy=q.w*q.y, wz=q.w*q.z;
    Mat4 m=Mat4::identity();
    m.at(0,0)=1.0F-2.0F*(yy+zz); m.at(0,1)=2.0F*(xy-wz); m.at(0,2)=2.0F*(xz+wy);
    m.at(1,0)=2.0F*(xy+wz); m.at(1,1)=1.0F-2.0F*(xx+zz); m.at(1,2)=2.0F*(yz-wx);
    m.at(2,0)=2.0F*(xz-wy); m.at(2,1)=2.0F*(yz+wx); m.at(2,2)=1.0F-2.0F*(xx+yy);
    return m;
}
Mat4 local_matrix(const Vec3& p, const Quaternion& r, const Vec3& s) noexcept {
    return Mat4::translation(p) * rotation_matrix(r) * Mat4::scaling(s);
}
Vec3 sample_vector(const std::vector<VectorKey>& keys, double time, const Vec3& fallback) noexcept {
    if(keys.empty()) return fallback;
    if(time<=keys.front().time) return keys.front().value;
    if(time>=keys.back().time) return keys.back().value;
    const auto upper=std::upper_bound(keys.begin(),keys.end(),time,
        [](double t,const VectorKey& key){return t<key.time;});
    const auto& b=*upper; const auto& a=*(upper-1);
    const double span=b.time-a.time;
    const float t=span>0.0 ? static_cast<float>((time-a.time)/span) : 0.0F;
    return a.value*(1.0F-t)+b.value*t;
}
Quaternion sample_rotation(const std::vector<RotationKey>& keys, double time,
                           const Quaternion& fallback) noexcept {
    if(keys.empty()) return fallback;
    if(time<=keys.front().time) return keys.front().value.normalized();
    if(time>=keys.back().time) return keys.back().value.normalized();
    const auto upper=std::upper_bound(keys.begin(),keys.end(),time,
        [](double t,const RotationKey& key){return t<key.time;});
    const auto& b=*upper; const auto& a=*(upper-1);
    const double span=b.time-a.time;
    const float t=span>0.0 ? static_cast<float>((time-a.time)/span) : 0.0F;
    return Quaternion::slerp(a.value,b.value,t);
}
bool finite_vec(const Vec3& v) noexcept {
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
}
}

float Quaternion::length() const noexcept { return std::sqrt(x*x+y*y+z*z+w*w); }
Quaternion Quaternion::normalized() const noexcept {
    const float n=length(); return n>epsilon ? Quaternion{x/n,y/n,z/n,w/n} : Quaternion{};
}
Quaternion Quaternion::slerp(const Quaternion& first,const Quaternion& second,float amount) noexcept {
    Quaternion a=first.normalized(), b=second.normalized();
    float cosine=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
    if(cosine<0.0F){ b={-b.x,-b.y,-b.z,-b.w}; cosine=-cosine; }
    const float t=std::clamp(amount,0.0F,1.0F);
    if(cosine>0.9995F)
        return Quaternion{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,
                          a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t}.normalized();
    const float angle=std::acos(std::clamp(cosine,-1.0F,1.0F));
    const float sine=std::sin(angle);
    const float wa=std::sin((1.0F-t)*angle)/sine, wb=std::sin(t*angle)/sine;
    return {a.x*wa+b.x*wb,a.y*wa+b.y*wb,a.z*wa+b.z*wb,a.w*wa+b.w*wb};
}

bool Skeleton::valid() const noexcept {
    if(bones.empty()) return false;
    std::unordered_set<std::string> names;
    for(std::size_t i=0;i<bones.size();++i){
        const auto& bone=bones[i];
        if(bone.name.empty() || !names.insert(bone.name).second ||
           bone.parent_index < -1 || bone.parent_index>=static_cast<int>(bones.size()) ||
           bone.parent_index==static_cast<int>(i) ||
           !finite_vec(bone.bind_translation)||!finite_vec(bone.bind_scale)||
           !std::isfinite(bone.bind_rotation.length())) return false;
    }
    return true;
}
int Skeleton::find_bone(const std::string& name) const noexcept {
    for(std::size_t i=0;i<bones.size();++i) if(bones[i].name==name) return static_cast<int>(i);
    return -1;
}
bool AnimationClip::valid(std::size_t count) const noexcept {
    if(name.empty() || !std::isfinite(duration_ticks) || duration_ticks<0.0 ||
       !std::isfinite(ticks_per_second) || ticks_per_second<=0.0) return false;
    for(const auto& track:tracks){
        if(track.bone_index>=count) return false;
        double previous=-std::numeric_limits<double>::infinity();
        for(const auto& key:track.translations){
            if(!std::isfinite(key.time)||key.time<previous||!finite_vec(key.value)) return false;
            previous=key.time;
        }
        previous=-std::numeric_limits<double>::infinity();
        for(const auto& key:track.rotations){
            if(!std::isfinite(key.time)||key.time<previous||!std::isfinite(key.value.length())) return false;
            previous=key.time;
        }
        previous=-std::numeric_limits<double>::infinity();
        for(const auto& key:track.scales){
            if(!std::isfinite(key.time)||key.time<previous||!finite_vec(key.value)) return false;
            previous=key.time;
        }
    }
    return true;
}

bool SkeletalAnimator::set_model(Skeleton skeleton,std::vector<AnimationClip> clips) {
    if(!skeleton.valid()) return false;
    for(const auto& clip:clips) if(!clip.valid(skeleton.bones.size())) return false;
    skeleton_=std::move(skeleton); clips_=std::move(clips);
    pose_.skin_matrices.assign(skeleton_.bones.size(),Mat4::identity());
    current_name_.clear(); previous_name_.clear(); time_seconds_=previous_time_seconds_=0.0;
    fade_duration_=fade_elapsed_=0.0F; playing_=false;
    std::vector<LocalPose> bind; bind.reserve(skeleton_.bones.size());
    for(const auto& bone:skeleton_.bones) bind.push_back({bone.bind_translation,bone.bind_rotation,bone.bind_scale});
    rebuild_pose(bind);
    return true;
}
const AnimationClip* SkeletalAnimator::find_clip(const std::string& name) const noexcept {
    for(const auto& clip:clips_) if(clip.name==name) return &clip;
    return nullptr;
}
bool SkeletalAnimator::play(const std::string& name,bool restart,float fade) {
    const auto* clip=find_clip(name);
    if(!clip) return false;
    if(current_name_==name && playing_ && !restart) return true;
    previous_name_=current_name_; previous_time_seconds_=time_seconds_;
    current_name_=name; time_seconds_=0.0; playing_=true;
    fade_duration_=std::max(0.0F,fade); fade_elapsed_=0.0F;
    if(previous_name_.empty()||fade_duration_<=0.0F) previous_name_.clear();
    return true;
}
void SkeletalAnimator::stop() noexcept { playing_=false; current_name_.clear(); previous_name_.clear(); time_seconds_=0.0; }
void SkeletalAnimator::sample_clip(const AnimationClip& clip,double seconds,std::vector<LocalPose>& output) const {
    output.clear(); output.reserve(skeleton_.bones.size());
    for(const auto& bone:skeleton_.bones) output.push_back({bone.bind_translation,bone.bind_rotation,bone.bind_scale});
    double ticks=seconds*clip.ticks_per_second;
    if(clip.duration_ticks>0.0){
        if(clip.looping) ticks=std::fmod(ticks,clip.duration_ticks);
        else ticks=std::clamp(ticks,0.0,clip.duration_ticks);
    }
    for(const auto& track:clip.tracks){
        if(track.bone_index>=output.size()) continue;
        auto& local=output[track.bone_index];
        local.translation=sample_vector(track.translations,ticks,local.translation);
        local.rotation=sample_rotation(track.rotations,ticks,local.rotation);
        local.scale=sample_vector(track.scales,ticks,local.scale);
    }
}
void SkeletalAnimator::rebuild_pose(const std::vector<LocalPose>& locals) {
    std::vector<Mat4> globals(skeleton_.bones.size(),Mat4::identity());
    pose_.skin_matrices.resize(skeleton_.bones.size());
    for(std::size_t i=0;i<skeleton_.bones.size();++i){
        const auto& bone=skeleton_.bones[i];
        const Mat4 local=local_matrix(locals[i].translation,locals[i].rotation,locals[i].scale);
        globals[i]=(bone.parent_index>=0 && static_cast<std::size_t>(bone.parent_index)<i)
            ? globals[static_cast<std::size_t>(bone.parent_index)]*local : local;
        pose_.skin_matrices[i]=globals[i]*bone.inverse_bind_matrix;
    }
}
void SkeletalAnimator::update(float delta) noexcept {
    if(!playing_||!std::isfinite(delta)||delta<=0.0F) return;
    const auto* current=find_clip(current_name_); if(!current) {stop();return;}
    time_seconds_+=delta;
    std::vector<LocalPose> current_pose;
    sample_clip(*current,time_seconds_,current_pose);
    if(!previous_name_.empty()&&fade_duration_>0.0F){
        const auto* previous=find_clip(previous_name_);
        if(previous){
            previous_time_seconds_+=delta;
            std::vector<LocalPose> old_pose; sample_clip(*previous,previous_time_seconds_,old_pose);
            fade_elapsed_=std::min(fade_duration_,fade_elapsed_+delta);
            const float blend=fade_elapsed_/fade_duration_;
            for(std::size_t i=0;i<current_pose.size();++i){
                current_pose[i].translation=old_pose[i].translation*(1.0F-blend)+current_pose[i].translation*blend;
                current_pose[i].scale=old_pose[i].scale*(1.0F-blend)+current_pose[i].scale*blend;
                current_pose[i].rotation=Quaternion::slerp(old_pose[i].rotation,current_pose[i].rotation,blend);
            }
            if(fade_elapsed_>=fade_duration_) previous_name_.clear();
        } else previous_name_.clear();
    }
    rebuild_pose(current_pose);
    if(!current->looping && current->duration_ticks>0.0 &&
       time_seconds_*current->ticks_per_second>=current->duration_ticks) playing_=false;
}
bool SkeletalAnimator::playing() const noexcept{return playing_;}
double SkeletalAnimator::time_seconds() const noexcept{return time_seconds_;}
const std::string& SkeletalAnimator::current_clip() const noexcept{return current_name_;}
const SkeletalPose& SkeletalAnimator::pose() const noexcept{return pose_;}
const Skeleton& SkeletalAnimator::skeleton() const noexcept{return skeleton_;}

bool skin_mesh(const MeshData& source,const SkeletalPose& pose,MeshData& destination) noexcept {
    if(!is_valid_mesh(source)||!pose.valid()) return false;
    destination=source;
    for(auto& vertex:destination.vertices){
        Vec3 position{vertex.position[0],vertex.position[1],vertex.position[2]};
        Vec3 normal{vertex.normal[0],vertex.normal[1],vertex.normal[2]};
        Vec3 skinned_position{},skinned_normal{};
        float total=0.0F;
        for(int influence=0;influence<4;++influence){
            const float weight=vertex.bone_weights[influence];
            const std::uint16_t index=vertex.bone_indices[influence];
            if(weight<=0.0F||index>=pose.skin_matrices.size()) continue;
            const Mat4& m=pose.skin_matrices[index];
            const Vec3 p{
                m.at(0,0)*position.x+m.at(0,1)*position.y+m.at(0,2)*position.z+m.at(0,3),
                m.at(1,0)*position.x+m.at(1,1)*position.y+m.at(1,2)*position.z+m.at(1,3),
                m.at(2,0)*position.x+m.at(2,1)*position.y+m.at(2,2)*position.z+m.at(2,3)};
            const Vec3 n{
                m.at(0,0)*normal.x+m.at(0,1)*normal.y+m.at(0,2)*normal.z,
                m.at(1,0)*normal.x+m.at(1,1)*normal.y+m.at(1,2)*normal.z,
                m.at(2,0)*normal.x+m.at(2,1)*normal.y+m.at(2,2)*normal.z};
            skinned_position=skinned_position+p*weight;
            skinned_normal=skinned_normal+n*weight;
            total+=weight;
        }
        if(total>epsilon){
            skinned_position=skinned_position/total;
            skinned_normal=skinned_normal.normalized();
            vertex.position[0]=skinned_position.x;vertex.position[1]=skinned_position.y;vertex.position[2]=skinned_position.z;
            vertex.normal[0]=skinned_normal.x;vertex.normal[1]=skinned_normal.y;vertex.normal[2]=skinned_normal.z;
        }
        for(int i=0;i<4;++i){vertex.bone_indices[i]=0;vertex.bone_weights[i]=0.0F;}
    }
    return true;
}

} // namespace mo2
