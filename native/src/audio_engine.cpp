#include "mo2/audio/audio_engine.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
namespace mo2::audio {
namespace {
bool finite(float v) noexcept { return std::isfinite(v); }
int key(Bus b) noexcept { return static_cast<int>(b); }
}
bool valid_source(const AudioSource&s) noexcept {
 return !s.asset.empty() && finite(s.volume)&&s.volume>=0&&s.volume<=1&&finite(s.pitch)&&s.pitch>0&&
 (!s.spatial.enabled || (finite(s.spatial.min_distance)&&finite(s.spatial.max_distance)&&finite(s.spatial.rolloff)&&finite(s.spatial.spread)&&s.spatial.min_distance>=0&&s.spatial.max_distance>s.spatial.min_distance&&s.spatial.rolloff>=0&&s.spatial.spread>=0&&s.spatial.spread<=1));
}
bool valid_bus_state(const BusState&s) noexcept {
 return finite(s.volume)&&s.volume>=0&&s.volume<=1&&finite(s.low_pass_hz)&&s.low_pass_hz>=20&&s.low_pass_hz<=20000&&finite(s.reverb_send)&&s.reverb_send>=0&&s.reverb_send<=1;
}
SpatialResult calculate_spatial(const Listener&l,const AudioSource&s) noexcept {
 SpatialResult out{};
 if(!s.spatial.enabled)return out;
 const Vec3 delta=s.position-l.position; const float distance=delta.length();
 const float clamped=std::clamp(distance,s.spatial.min_distance,s.spatial.max_distance);
 const float span=std::max(0.0001F,s.spatial.max_distance-s.spatial.min_distance);
 const float normalized=std::clamp((clamped-s.spatial.min_distance)/span,0.0F,1.0F);
 out.gain=std::pow(std::max(0.0F,1.0F-normalized),s.spatial.rolloff);
 const Vec3 right=Vec3::cross(l.forward.normalized(),l.up.normalized()).normalized();
 out.pan=std::clamp(Vec3::dot(delta.normalized(),right),-1.0F,1.0F)*s.spatial.spread;
 return out;
}
bool AudioEngine::set_bus(Bus b,const BusState&s) noexcept {
 if(!valid_bus_state(s)) { return false; }
 buses_[key(b)]=s;
 refresh_spatial_mix();
 return true;
}
const BusState& AudioEngine::bus(Bus b) const noexcept {
 static const BusState defaults{}; const auto it=buses_.find(key(b)); return it==buses_.end()?defaults:it->second;
}
VoiceParameters AudioEngine::parameters_for(const AudioSource&s) const noexcept {
 const auto spatial=calculate_spatial(listener_,s); const auto& channel=bus(s.bus); const auto& master=bus(Bus::Master);
 VoiceParameters p; p.gain=s.volume*spatial.gain*channel.volume*master.volume;
 if(channel.muted||master.muted) { p.gain=0; }
 p.pitch=s.pitch; p.pan=spatial.pan; p.low_pass_hz=std::min(channel.low_pass_hz,master.low_pass_hz);
 p.reverb_send=std::max(channel.reverb_send,master.reverb_send); p.looping=s.looping; return p;
}
VoiceId AudioEngine::play(const AudioSource&s) {
 if(!backend_||!valid_source(s)||next_id_==0) { return 0; }
 const auto params=parameters_for(s); const VoiceId id=backend_->play(s,params);
 if(id==0) { return 0; }
 voices_[id]={s,params};
 return id;
}
bool AudioEngine::stop(VoiceId id) noexcept {
 const auto it=voices_.find(id);
 if(it==voices_.end()) { return false; }
 if(backend_) { backend_->stop(id); }
 voices_.erase(it);
 return true;
}
bool AudioEngine::pause(VoiceId id,bool value) noexcept {
 if(!voices_.contains(id)||!backend_) { return false; }
 backend_->pause(id,value);
 return true;
}
void AudioEngine::update_source_position(VoiceId id,const Vec3&p) noexcept {
 const auto it=voices_.find(id);
 if(it==voices_.end()) { return; }
 it->second.source.position=p; it->second.parameters=parameters_for(it->second.source);
 if(backend_) { backend_->update(id,it->second.parameters); }
}
void AudioEngine::refresh_spatial_mix() noexcept {
 for(auto&[id,voice]:voices_){
  voice.parameters=parameters_for(voice.source);
  if(backend_) { backend_->update(id,voice.parameters); }
 }
}
} // namespace mo2::audio
