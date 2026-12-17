#pragma once

#include "mo2/core/scene.hpp"

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace mo2 {

enum class PhysicsDimension { TwoD, ThreeD };
enum class BodyType { Static, Dynamic, Kinematic };

struct RigidBody {
    BodyType type{BodyType::Dynamic};
    float mass{1.0F};
    Vec3 linear_velocity{};
    Vec3 accumulated_force{};
    Vec3 constant_acceleration{};
    float linear_drag{0.0F};
    float restitution{0.0F};
    float friction{0.5F};
    bool use_gravity{true};
    bool enabled{true};
};

struct BoxCollider {
    Vec3 half_extents{0.5F, 0.5F, 0.5F};
    Vec3 offset{};
    bool enabled{true};
    bool is_trigger{false};
};

struct PhysicsContact {
    EntityId entity_a{0};
    EntityId entity_b{0};
    Vec3 normal{}; // Direction from A toward B.
    float penetration{0.0F};
    bool is_trigger{false};
};

struct PhysicsSettings {
    PhysicsDimension dimension{PhysicsDimension::ThreeD};
    Vec3 gravity{0.0F, -9.81F, 0.0F};
    float fixed_time_step{1.0F / 60.0F};
    unsigned int max_substeps{8};
    float position_correction{0.8F};
    float penetration_slop{0.001F};
};

class PhysicsWorld {
public:
    explicit PhysicsWorld(PhysicsSettings settings = {});

    bool add_body(EntityId entity, RigidBody body = {}, BoxCollider collider = {});
    bool remove_body(EntityId entity);
    RigidBody* body(EntityId entity) noexcept;
    const RigidBody* body(EntityId entity) const noexcept;
    BoxCollider* collider(EntityId entity) noexcept;
    const BoxCollider* collider(EntityId entity) const noexcept;

    bool apply_force(EntityId entity, const Vec3& force) noexcept;
    bool apply_impulse(EntityId entity, const Vec3& impulse) noexcept;
    void set_gravity(const Vec3& gravity) noexcept;
    const Vec3& gravity() const noexcept;
    void set_dimension(PhysicsDimension dimension) noexcept;
    PhysicsDimension dimension() const noexcept;
    const PhysicsSettings& settings() const noexcept;

    // Advances a scene using fixed substeps. Returns contacts found during this step.
    std::vector<PhysicsContact> step(Scene& scene, float delta_time);
    const std::vector<PhysicsContact>& contacts() const noexcept;

private:
    struct Bounds { Vec3 minimum; Vec3 maximum; };
    struct Overlap { int axis; float depth; float normal_sign; };

    static bool finite(const Vec3& value) noexcept;
    static float inverse_mass(const RigidBody* body) noexcept;
    Bounds bounds(const Entity& entity, const BoxCollider& collider) const noexcept;
    bool overlap(const Bounds& a, const Bounds& b, Overlap& result) const noexcept;
    void simulate_substep(Scene& scene, float delta_time, std::vector<PhysicsContact>& contacts);

    PhysicsSettings settings_;
    std::unordered_map<EntityId, RigidBody> bodies_;
    std::unordered_map<EntityId, BoxCollider> colliders_;
    std::vector<PhysicsContact> contacts_;
};

} // namespace mo2
