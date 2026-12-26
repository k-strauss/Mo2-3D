#include "mo2/net/replication.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace mo2::net {
namespace {
bool finite(float v) noexcept { return std::isfinite(v); }
bool finite_vec(const Vec3& v) noexcept { return finite(v.x)&&finite(v.y)&&finite(v.z); }
std::int32_t quantize_position(float v) noexcept {
    const double q=std::round(static_cast<double>(v)*1000.0);
    return static_cast<std::int32_t>(std::clamp(q,
        static_cast<double>(std::numeric_limits<std::int32_t>::min()),
        static_cast<double>(std::numeric_limits<std::int32_t>::max())));
}
std::int16_t quantize_small(float v, float scale) noexcept {
    const float q=std::round(v*scale);
    return static_cast<std::int16_t>(std::clamp(q,-32767.0F,32767.0F));
}
float dequantize(std::int16_t v,float scale) noexcept { return static_cast<float>(v)/scale; }
bool same(const Vec3&a,const Vec3&b) noexcept { return a==b; }
}
bool valid_state(const ReplicatedEntityState&s) noexcept {
    return s.entity!=0 && std::isfinite(s.server_time) &&
        finite_vec(s.transform.position)&&finite_vec(s.transform.rotation)&&
        finite_vec(s.transform.scale)&&finite_vec(s.velocity);
}
QuantizedEntityDelta make_delta(const ReplicatedEntityState&base,
                                const ReplicatedEntityState&now) noexcept {
    QuantizedEntityDelta d{};
    d.entity=now.entity; d.sequence=now.sequence; d.server_time=now.server_time;
    if(!valid_state(base)||!valid_state(now)||base.entity!=now.entity)return d;
    if(!same(base.transform.position,now.transform.position)) {
        d.fields|=PositionField;
        d.position={quantize_position(now.transform.position.x),quantize_position(now.transform.position.y),quantize_position(now.transform.position.z)};
    }
    if(!same(base.transform.rotation,now.transform.rotation)) {
        d.fields|=RotationField;
        d.rotation={quantize_small(now.transform.rotation.x,100.0F),quantize_small(now.transform.rotation.y,100.0F),quantize_small(now.transform.rotation.z,100.0F)};
    }
    if(!same(base.transform.scale,now.transform.scale)) {
        d.fields|=ScaleField;
        d.scale={quantize_small(now.transform.scale.x,1000.0F),quantize_small(now.transform.scale.y,1000.0F),quantize_small(now.transform.scale.z,1000.0F)};
    }
    if(!same(base.velocity,now.velocity)) {
        d.fields|=VelocityField;
        d.velocity={quantize_small(now.velocity.x,100.0F),quantize_small(now.velocity.y,100.0F),quantize_small(now.velocity.z,100.0F)};
    }
    return d;
}
bool apply_delta(const ReplicatedEntityState&base,const QuantizedEntityDelta&d,
                 ReplicatedEntityState&out) noexcept {
    constexpr std::uint16_t known=PositionField|RotationField|ScaleField|VelocityField;
    if(!valid_state(base)||d.entity==0||d.entity!=base.entity||
       d.sequence<=base.sequence||!std::isfinite(d.server_time)||
       (d.fields&static_cast<std::uint16_t>(~known))!=0)return false;
    out=base; out.sequence=d.sequence; out.server_time=d.server_time;
    if(d.fields&PositionField) out.transform.position={d.position[0]/1000.0F,d.position[1]/1000.0F,d.position[2]/1000.0F};
    if(d.fields&RotationField) out.transform.rotation={dequantize(d.rotation[0],100.0F),dequantize(d.rotation[1],100.0F),dequantize(d.rotation[2],100.0F)};
    if(d.fields&ScaleField) out.transform.scale={dequantize(d.scale[0],1000.0F),dequantize(d.scale[1],1000.0F),dequantize(d.scale[2],1000.0F)};
    if(d.fields&VelocityField) out.velocity={dequantize(d.velocity[0],100.0F),dequantize(d.velocity[1],100.0F),dequantize(d.velocity[2],100.0F)};
    return valid_state(out);
}
SnapshotBuffer::SnapshotBuffer(std::size_t capacity):capacity_(std::max<std::size_t>(2,capacity)){}
bool SnapshotBuffer::push(const ReplicatedEntityState&s) {
    if(!valid_state(s))return false;
    auto& q=snapshots_[s.entity];
    if(!q.empty()&&s.sequence<=q.back().sequence)return false;
    q.push_back(s); while(q.size()>capacity_)q.pop_front(); return true;
}
bool SnapshotBuffer::sample(EntityNetId id,double time,ReplicatedEntityState&out) const noexcept {
    const auto it=snapshots_.find(id);
    if(it==snapshots_.end()||it->second.empty()||!std::isfinite(time))return false;
    const auto&q=it->second;
    if(time<=q.front().server_time){out=q.front();return true;}
    if(time>=q.back().server_time){out=q.back();return true;}
    for(std::size_t i=1;i<q.size();++i) {
        const auto&a=q[i-1];const auto&b=q[i];
        if(time<=b.server_time) {
            const double span=b.server_time-a.server_time;
            if(span<=0.0)return false;
            const float t=static_cast<float>((time-a.server_time)/span);
            out=a;out.sequence=b.sequence;out.server_time=time;
            out.transform.position=a.transform.position+(b.transform.position-a.transform.position)*t;
            out.transform.rotation=a.transform.rotation+(b.transform.rotation-a.transform.rotation)*t;
            out.transform.scale=a.transform.scale+(b.transform.scale-a.transform.scale)*t;
            out.velocity=a.velocity+(b.velocity-a.velocity)*t;
            return true;
        }
    }
    return false;
}
std::size_t SnapshotBuffer::size(EntityNetId id) const noexcept {
    const auto it=snapshots_.find(id);return it==snapshots_.end()?0:it->second.size();
}
bool ClientPrediction::predict(const PredictedInput&input) {
    if(!finite_vec(input.displacement)||(!pending_.empty()&&input.tick<=last_tick_))return false;
    position_=position_+input.displacement;pending_.push_back(input);last_tick_=input.tick;return true;
}
bool ClientPrediction::reconcile(const Vec3&authoritative,std::uint32_t ack) noexcept {
    if(!finite_vec(authoritative)||(!pending_.empty()&&ack>last_tick_))return false;
    position_=authoritative;
    while(!pending_.empty()&&pending_.front().tick<=ack)pending_.pop_front();
    for(const auto&input:pending_)position_=position_+input.displacement;
    return true;
}
} // namespace mo2::net
