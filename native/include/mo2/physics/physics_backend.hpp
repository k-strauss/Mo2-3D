#pragma once

#include "mo2/physics/physics_world.hpp"

#include <memory>
#include <string>

namespace mo2 {

enum class PhysicsBackendKind { Builtin, Jolt, PhysX, Bullet, Custom };

struct PhysicsBackendCapabilities {
    bool two_dimensional{true};
    bool three_dimensional{true};
    bool rigid_bodies{true};
    bool triggers{true};
    bool joints{false};
    bool cloth{false};
    bool vehicles{false};
    bool continuous_collision{false};
    bool scene_queries{false};
};

struct PhysicsWorldDescriptor {
    PhysicsSettings simulation{};
    unsigned int solver_iterations{8};
    std::size_t maximum_bodies{100000};
    std::size_t maximum_contacts{100000};
    bool enable_sleeping{false};
    bool deterministic{true};
};

bool is_valid_physics_world_descriptor(const PhysicsWorldDescriptor& descriptor,
                                       std::string* error = nullptr);

class PhysicsBackend {
public:
    virtual ~PhysicsBackend() = default;
    virtual PhysicsBackendKind backend_kind() const noexcept = 0;
    virtual PhysicsBackendCapabilities capabilities() const noexcept = 0;
    virtual bool initialized() const noexcept = 0;
    virtual bool initialize(const PhysicsWorldDescriptor& descriptor,
                             std::string* error = nullptr) = 0;
    virtual void shutdown() noexcept = 0;
    virtual const std::vector<PhysicsContact>& step(Scene& scene, float delta_time) = 0;
};

class BuiltinPhysicsBackend final : public PhysicsBackend {
public:
    PhysicsBackendKind backend_kind() const noexcept override;
    PhysicsBackendCapabilities capabilities() const noexcept override;
    bool initialized() const noexcept override;
    bool initialize(const PhysicsWorldDescriptor& descriptor,
                    std::string* error = nullptr) override;
    void shutdown() noexcept override;
    const std::vector<PhysicsContact>& step(Scene& scene, float delta_time) override;

    PhysicsWorld* world() noexcept;
    const PhysicsWorld* world() const noexcept;

private:
    std::unique_ptr<PhysicsWorld> world_;
    std::vector<PhysicsContact> last_contacts_;
};

} // namespace mo2
