#pragma once

#include "mo2/core/scene.hpp"
#include "mo2/physics/physics_world.hpp"

#include <cstdint>
#include <vector>

namespace mo2 {

/**
 * Settings for the first native runtime slice.
 * Rendering, scripting and platform windows remain owned by their current
 * host integrations until their dedicated migration phases.
 */
struct RuntimeSettings {
    float max_frame_delta{0.25F};
    PhysicsSettings physics{};
};

struct RuntimeFrameReport {
    bool advanced{false};
    float applied_delta{0.0F};
    std::uint64_t frame_index{0};
    std::vector<PhysicsContact> contacts;
};

/**
 * Small native session that owns a scene and its physics world.
 *
 * This is the first incremental replacement boundary for the Python
 * EngineSession. It deliberately does not start a renderer or load scripts.
 */
class EngineRuntime {
public:
    explicit EngineRuntime(RuntimeSettings settings = {});

    bool start() noexcept;
    void stop() noexcept;
    bool running() const noexcept;

    Scene& scene() noexcept;
    const Scene& scene() const noexcept;
    PhysicsWorld& physics() noexcept;
    const PhysicsWorld& physics() const noexcept;

    RuntimeFrameReport update(float delta_time);
    std::uint64_t frame_count() const noexcept;
    float last_delta_time() const noexcept;

private:
    RuntimeSettings settings_;
    Scene scene_;
    PhysicsWorld physics_;
    bool running_{false};
    std::uint64_t frame_count_{0};
    float last_delta_time_{0.0F};
};

} // namespace mo2
