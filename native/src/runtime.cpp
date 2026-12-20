#include "mo2/core/runtime.hpp"

#include <cmath>

namespace mo2 {

EngineRuntime::EngineRuntime(RuntimeSettings settings)
    : settings_(settings), physics_(settings.physics) {
    if (!std::isfinite(settings_.max_frame_delta) || settings_.max_frame_delta <= 0.0F) {
        settings_.max_frame_delta = 0.25F;
    }
}

bool EngineRuntime::start() noexcept {
    running_ = true;
    return running_;
}

void EngineRuntime::stop() noexcept {
    running_ = false;
}

bool EngineRuntime::running() const noexcept {
    return running_;
}

Scene& EngineRuntime::scene() noexcept {
    return scene_;
}

const Scene& EngineRuntime::scene() const noexcept {
    return scene_;
}

PhysicsWorld& EngineRuntime::physics() noexcept {
    return physics_;
}

const PhysicsWorld& EngineRuntime::physics() const noexcept {
    return physics_;
}

RuntimeFrameReport EngineRuntime::update(float delta_time) {
    RuntimeFrameReport report;
    report.frame_index = frame_count_;

    if (!running_ || !std::isfinite(delta_time) || delta_time <= 0.0F) {
        return report;
    }

    const float safe_delta = delta_time > settings_.max_frame_delta
        ? settings_.max_frame_delta
        : delta_time;

    report.contacts = physics_.step(scene_, safe_delta);
    report.advanced = true;
    report.applied_delta = safe_delta;
    report.frame_index = ++frame_count_;
    last_delta_time_ = safe_delta;
    return report;
}

std::uint64_t EngineRuntime::frame_count() const noexcept {
    return frame_count_;
}

float EngineRuntime::last_delta_time() const noexcept {
    return last_delta_time_;
}

} // namespace mo2
