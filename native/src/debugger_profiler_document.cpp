#include "mo2/editor/debugger_profiler_document.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
namespace mo2::editor {
namespace {
bool valid_duration(double v) noexcept { return std::isfinite(v) && v >= 0.0; }
bool valid_optional(const std::optional<double>& v) noexcept { return !v || valid_duration(*v); }
}
SourceBreakpoint* DebuggerDocument::find_breakpoint(BreakpointId id) noexcept {
 auto it=std::find_if(breakpoints_.begin(),breakpoints_.end(),[id](const auto& b){return b.id==id;});
 return it==breakpoints_.end()?nullptr:&*it;
}
BreakpointId DebuggerDocument::add_breakpoint(std::string file,std::uint32_t line) {
 if(file.empty()||line==0||next_id_==0||next_id_==std::numeric_limits<BreakpointId>::max()) return 0;
 auto it=std::find_if(breakpoints_.begin(),breakpoints_.end(),[&](const auto& b){return b.file==file&&b.line==line;});
 if(it!=breakpoints_.end()) return it->id;
 auto id=next_id_++; breakpoints_.push_back({id,std::move(file),line,true}); return id;
}
bool DebuggerDocument::remove_breakpoint(BreakpointId id) {
 auto it=std::find_if(breakpoints_.begin(),breakpoints_.end(),[id](const auto& b){return b.id==id;});
 if(it==breakpoints_.end()) { return false; }
 breakpoints_.erase(it);
 return true;
}
bool DebuggerDocument::set_breakpoint_enabled(BreakpointId id,bool enabled) {
 auto* b=find_breakpoint(id);
 if(!b) { return false; }
 b->enabled=enabled;
 return true;
}
const std::vector<SourceBreakpoint>& DebuggerDocument::breakpoints() const noexcept{return breakpoints_;}
bool DebuggerDocument::has_enabled_breakpoint(const std::string& f,std::uint32_t l) const noexcept {
 return std::any_of(breakpoints_.begin(),breakpoints_.end(),[&](const auto& b){return b.enabled&&b.file==f&&b.line==l;});
}
bool DebuggerDocument::attach(){if(state_!=DebugExecutionState::Detached){return false;}state_=DebugExecutionState::Ready;step_count_=0;return true;}
void DebuggerDocument::detach() noexcept{state_=DebugExecutionState::Detached;step_count_=0;}
bool DebuggerDocument::start() noexcept{if(state_!=DebugExecutionState::Ready&&state_!=DebugExecutionState::Paused){return false;}state_=DebugExecutionState::Running;return true;}
bool DebuggerDocument::pause() noexcept{if(state_!=DebugExecutionState::Running){return false;}state_=DebugExecutionState::Paused;return true;}
bool DebuggerDocument::resume() noexcept{return start();}
bool DebuggerDocument::step_into() noexcept{if(state_!=DebugExecutionState::Paused){return false;}if(step_count_!=std::numeric_limits<std::uint64_t>::max()){++step_count_;}return true;}
bool DebuggerDocument::step_over() noexcept{return step_into();}
bool DebuggerDocument::step_out() noexcept{return step_into();}
DebugExecutionState DebuggerDocument::state() const noexcept{return state_;}
std::uint64_t DebuggerDocument::step_count() const noexcept{return step_count_;}
ProfilerDocument::ProfilerDocument(std::size_t cap,double budget):capacity_(cap?cap:1),frame_budget_ms_(budget){
 if(!valid_duration(frame_budget_ms_)||frame_budget_ms_==0.0) { frame_budget_ms_=16.6666667; }
}
bool ProfilerDocument::record_frame(double cpu,std::optional<double> gpu){
 if(!valid_duration(cpu)||!valid_optional(gpu)||next_frame_==std::numeric_limits<std::uint64_t>::max()) { return false; }
 frames_.push_back({next_frame_++,cpu,gpu,{}});
 if(frames_.size()>capacity_) { frames_.erase(frames_.begin()); }
 return true;
}
bool ProfilerDocument::add_scope(std::uint64_t frame,std::string name,std::string category,double cpu,std::optional<double> gpu){
 if(name.empty()||category.empty()||!valid_duration(cpu)||!valid_optional(gpu)) { return false; }
 auto it=std::find_if(frames_.begin(),frames_.end(),[frame](const auto& f){return f.frame==frame;});
 if(it==frames_.end()) { return false; }
 it->scopes.push_back({std::move(name),std::move(category),cpu,gpu});
 return true;
}
bool ProfilerDocument::set_capacity(std::size_t cap){
 if(!cap) { return false; }
 capacity_=cap;
 if(frames_.size()>cap) {
  frames_.erase(frames_.begin(),frames_.begin()+static_cast<std::ptrdiff_t>(frames_.size()-cap));
 }
 return true;
}
bool ProfilerDocument::set_frame_budget(double ms) noexcept{
 if(!valid_duration(ms)||ms==0.0) { return false; }
 frame_budget_ms_=ms;
 return true;
}
void ProfilerDocument::clear() noexcept{frames_.clear();next_frame_=0;}
const std::vector<ProfileFrameSample>& ProfilerDocument::frames()const noexcept{return frames_;}
const ProfileFrameSample* ProfilerDocument::latest_frame()const noexcept{return frames_.empty()?nullptr:&frames_.back();}
ProfileStatistics ProfilerDocument::statistics()const noexcept{
 ProfileStatistics r;r.frame_count=frames_.size();double cpu=0.0,gpu=0.0;
 for(const auto& f:frames_){cpu+=f.cpu_ms;r.maximum_cpu_ms=std::max(r.maximum_cpu_ms,f.cpu_ms);if(f.cpu_ms>frame_budget_ms_){++r.over_budget_frames;}
  if(f.gpu_ms){gpu+=*f.gpu_ms;r.maximum_gpu_ms=std::max(r.maximum_gpu_ms,*f.gpu_ms);++r.gpu_sample_count;}}
 if(r.frame_count){r.average_cpu_ms=cpu/r.frame_count;}
 if(r.gpu_sample_count){r.average_gpu_ms=gpu/r.gpu_sample_count;}
 return r;
}
double ProfilerDocument::frame_budget_ms()const noexcept{return frame_budget_ms_;}
} // namespace mo2::editor
