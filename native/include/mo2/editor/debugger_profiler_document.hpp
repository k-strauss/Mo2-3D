#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace mo2::editor {
using BreakpointId = std::uint64_t;
struct SourceBreakpoint { BreakpointId id{0}; std::string file; std::uint32_t line{1}; bool enabled{true}; };
enum class DebugExecutionState : std::uint8_t { Detached, Ready, Running, Paused };
class DebuggerDocument {
public:
 BreakpointId add_breakpoint(std::string file, std::uint32_t line);
 bool remove_breakpoint(BreakpointId id);
 bool set_breakpoint_enabled(BreakpointId id, bool enabled);
 const std::vector<SourceBreakpoint>& breakpoints() const noexcept;
 bool has_enabled_breakpoint(const std::string& file, std::uint32_t line) const noexcept;
 bool attach(); void detach() noexcept; bool start() noexcept; bool pause() noexcept; bool resume() noexcept;
 bool step_into() noexcept; bool step_over() noexcept; bool step_out() noexcept;
 DebugExecutionState state() const noexcept; std::uint64_t step_count() const noexcept;
private:
 SourceBreakpoint* find_breakpoint(BreakpointId id) noexcept;
 std::vector<SourceBreakpoint> breakpoints_; BreakpointId next_id_{1};
 DebugExecutionState state_{DebugExecutionState::Detached}; std::uint64_t step_count_{0};
};
struct ProfileScopeSample { std::string name; std::string category; double cpu_ms{0.0}; std::optional<double> gpu_ms; };
struct ProfileFrameSample { std::uint64_t frame{0}; double cpu_ms{0.0}; std::optional<double> gpu_ms; std::vector<ProfileScopeSample> scopes; };
struct ProfileStatistics {
 std::size_t frame_count{0}; double average_cpu_ms{0.0}; double maximum_cpu_ms{0.0};
 double average_gpu_ms{0.0}; double maximum_gpu_ms{0.0}; std::size_t gpu_sample_count{0};
 std::size_t over_budget_frames{0};
};
class ProfilerDocument {
public:
 explicit ProfilerDocument(std::size_t capacity=600, double frame_budget_ms=16.6666667);
 bool record_frame(double cpu_ms, std::optional<double> gpu_ms=std::nullopt);
 bool add_scope(std::uint64_t frame, std::string name, std::string category, double cpu_ms, std::optional<double> gpu_ms=std::nullopt);
 bool set_capacity(std::size_t capacity); bool set_frame_budget(double milliseconds) noexcept; void clear() noexcept;
 const std::vector<ProfileFrameSample>& frames() const noexcept;
 const ProfileFrameSample* latest_frame() const noexcept;
 ProfileStatistics statistics() const noexcept; double frame_budget_ms() const noexcept;
private:
 std::vector<ProfileFrameSample> frames_; std::size_t capacity_; double frame_budget_ms_; std::uint64_t next_frame_{0};
};
} // namespace mo2::editor
