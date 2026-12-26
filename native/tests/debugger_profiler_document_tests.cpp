#include "mo2/editor/debugger_profiler_document.hpp"
#include <cassert>
#include <cmath>
#include <limits>
using namespace mo2::editor;
int main(){
 DebuggerDocument d;assert(d.state()==DebugExecutionState::Detached);
 auto bp=d.add_breakpoint("src/game.mo2",12);assert(bp!=0);assert(d.add_breakpoint("src/game.mo2",12)==bp);
 assert(d.has_enabled_breakpoint("src/game.mo2",12));assert(d.set_breakpoint_enabled(bp,false));assert(!d.has_enabled_breakpoint("src/game.mo2",12));
 assert(!d.remove_breakpoint(999));assert(d.attach());assert(!d.attach());assert(d.start());assert(d.pause());
 assert(d.step_into());assert(d.step_over());assert(d.step_out());assert(d.step_count()==3);assert(d.resume());d.detach();assert(d.state()==DebugExecutionState::Detached);
 ProfilerDocument p(3,16.0);assert(p.record_frame(10.0,4.0));assert(p.add_scope(0,"physics","CPU",2.5,1.0));
 assert(p.record_frame(18.0));assert(p.record_frame(14.0,5.0));assert(!p.record_frame(-1.0));
 assert(!p.record_frame(std::numeric_limits<double>::quiet_NaN()));assert(!p.record_frame(1.0,-2.0));assert(!p.add_scope(99,"missing","CPU",1.0));
 auto s=p.statistics();assert(s.frame_count==3);assert(std::abs(s.average_cpu_ms-14.0)<1e-9);assert(s.maximum_cpu_ms==18.0);
 assert(s.gpu_sample_count==2);assert(s.over_budget_frames==1);assert(p.latest_frame()&&p.latest_frame()->frame==2);
 assert(p.set_capacity(2));assert(p.frames().size()==2);assert(p.frames().front().frame==1);assert(!p.set_capacity(0));
 assert(!p.set_frame_budget(0.0));assert(p.set_frame_budget(20.0));p.clear();assert(p.frames().empty());assert(p.record_frame(3.0));assert(p.latest_frame()->frame==0);
 return 0;
}