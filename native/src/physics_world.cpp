#include "mo2/physics/physics_world.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace mo2 {
namespace {
float component(const Vec3& value, int axis) noexcept {
    return axis == 0 ? value.x : (axis == 1 ? value.y : value.z);
}
void set_component(Vec3& value, int axis, float number) noexcept {
    if (axis == 0) value.x = number;
    else if (axis == 1) value.y = number;
    else value.z = number;
}
}

PhysicsWorld::PhysicsWorld(PhysicsSettings settings) : settings_(settings) {
    if (!std::isfinite(settings_.fixed_time_step) || settings_.fixed_time_step <= 0.0F)
        settings_.fixed_time_step = 1.0F / 60.0F;
    settings_.max_substeps = std::max(1U, settings_.max_substeps);
    settings_.position_correction = std::clamp(settings_.position_correction, 0.0F, 1.0F);
    settings_.penetration_slop = std::max(0.0F, settings_.penetration_slop);
    if (!finite(settings_.gravity)) settings_.gravity = {0.0F, -9.81F, 0.0F};
}

bool PhysicsWorld::finite(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

float PhysicsWorld::inverse_mass(const RigidBody* value) noexcept {
    if (!value || !value->enabled || value->type != BodyType::Dynamic ||
        !std::isfinite(value->mass) || value->mass <= 0.0F) return 0.0F;
    return 1.0F / value->mass;
}

bool PhysicsWorld::add_body(EntityId id, RigidBody body_value, BoxCollider collider_value) {
    if (id == 0 || !std::isfinite(body_value.mass) || body_value.mass <= 0.0F ||
        !finite(body_value.linear_velocity) || !finite(body_value.accumulated_force) ||
        !finite(body_value.constant_acceleration) || !std::isfinite(body_value.linear_drag) ||
        !std::isfinite(body_value.restitution) || !std::isfinite(body_value.friction) ||
        !finite(collider_value.half_extents) || !finite(collider_value.offset) ||
        collider_value.half_extents.x <= 0.0F || collider_value.half_extents.y <= 0.0F ||
        collider_value.half_extents.z <= 0.0F) return false;
    body_value.linear_drag = std::max(0.0F, body_value.linear_drag);
    body_value.restitution = std::clamp(body_value.restitution, 0.0F, 1.0F);
    body_value.friction = std::clamp(body_value.friction, 0.0F, 1.0F);
    bodies_[id] = body_value;
    colliders_[id] = collider_value;
    return true;
}

bool PhysicsWorld::remove_body(EntityId id) {
    colliders_.erase(id);
    return bodies_.erase(id) != 0;
}
RigidBody* PhysicsWorld::body(EntityId id) noexcept {
    const auto it = bodies_.find(id); return it == bodies_.end() ? nullptr : &it->second;
}
const RigidBody* PhysicsWorld::body(EntityId id) const noexcept {
    const auto it = bodies_.find(id); return it == bodies_.end() ? nullptr : &it->second;
}
BoxCollider* PhysicsWorld::collider(EntityId id) noexcept {
    const auto it = colliders_.find(id); return it == colliders_.end() ? nullptr : &it->second;
}
const BoxCollider* PhysicsWorld::collider(EntityId id) const noexcept {
    const auto it = colliders_.find(id); return it == colliders_.end() ? nullptr : &it->second;
}

bool PhysicsWorld::apply_force(EntityId id, const Vec3& force) noexcept {
    auto* value = body(id);
    if (!value || !value->enabled || value->type != BodyType::Dynamic || !finite(force)) return false;
    value->accumulated_force = value->accumulated_force + force;
    return true;
}
bool PhysicsWorld::apply_impulse(EntityId id, const Vec3& impulse) noexcept {
    auto* value = body(id);
    if (!value || !value->enabled || value->type != BodyType::Dynamic || !finite(impulse)) return false;
    value->linear_velocity = value->linear_velocity + impulse * inverse_mass(value);
    return true;
}
void PhysicsWorld::set_gravity(const Vec3& value) noexcept {
    if (finite(value)) settings_.gravity = value;
}
const Vec3& PhysicsWorld::gravity() const noexcept { return settings_.gravity; }
void PhysicsWorld::set_dimension(PhysicsDimension value) noexcept { settings_.dimension = value; }
PhysicsDimension PhysicsWorld::dimension() const noexcept { return settings_.dimension; }
const PhysicsSettings& PhysicsWorld::settings() const noexcept { return settings_; }

PhysicsWorld::Bounds PhysicsWorld::bounds(const Entity& entity, const BoxCollider& shape) const noexcept {
    Vec3 half{shape.half_extents.x * std::fabs(entity.transform.scale.x),
              shape.half_extents.y * std::fabs(entity.transform.scale.y),
              shape.half_extents.z * std::fabs(entity.transform.scale.z)};
    const Vec3 center = entity.transform.position + shape.offset;
    return {center - half, center + half};
}

bool PhysicsWorld::overlap(const Bounds& a, const Bounds& b, Overlap& result) const noexcept {
    const int axis_count = settings_.dimension == PhysicsDimension::TwoD ? 2 : 3;
    float smallest = INFINITY;
    int selected = 0;
    for (int axis = 0; axis < axis_count; ++axis) {
        const float depth = std::min(component(a.maximum, axis), component(b.maximum, axis)) -
                            std::max(component(a.minimum, axis), component(b.minimum, axis));
        if (depth <= 0.0F) return false;
        if (depth < smallest) { smallest = depth; selected = axis; }
    }
    const float center_a = (component(a.minimum, selected) + component(a.maximum, selected)) * 0.5F;
    const float center_b = (component(b.minimum, selected) + component(b.maximum, selected)) * 0.5F;
    result = {selected, smallest, center_b >= center_a ? 1.0F : -1.0F};
    return true;
}

void PhysicsWorld::simulate_substep(Scene& scene, float dt, std::vector<PhysicsContact>& found) {
    for (auto& [id, rb] : bodies_) {
        Entity* entity = scene.find_entity(id);
        if (!entity || !entity->active || !rb.enabled || rb.type != BodyType::Dynamic) {
            rb.accumulated_force = {};
            continue;
        }
        const float inv_mass = inverse_mass(&rb);
        Vec3 acceleration = rb.constant_acceleration + rb.accumulated_force * inv_mass;
        if (rb.use_gravity) acceleration = acceleration + settings_.gravity;
        rb.linear_velocity = rb.linear_velocity + acceleration * dt;
        const float damping = std::max(0.0F, 1.0F - rb.linear_drag * dt);
        rb.linear_velocity = rb.linear_velocity * damping;
        if (settings_.dimension == PhysicsDimension::TwoD) rb.linear_velocity.z = 0.0F;
        entity->transform.position = entity->transform.position + rb.linear_velocity * dt;
        if (settings_.dimension == PhysicsDimension::TwoD) entity->transform.position.z = 0.0F;
        rb.accumulated_force = {};
    }

    std::vector<EntityId> ids;
    ids.reserve(colliders_.size());
    for (const auto& [id, shape] : colliders_) {
        const Entity* entity = scene.find_entity(id);
        if (shape.enabled && entity && entity->active) ids.push_back(id);
    }
    std::sort(ids.begin(), ids.end());

    for (std::size_t i = 0; i < ids.size(); ++i) {
        const EntityId a_id = ids[i];
        Entity* a_entity = scene.find_entity(a_id);
        BoxCollider* a_shape = collider(a_id);
        if (!a_entity || !a_shape) continue;
        for (std::size_t j = i + 1; j < ids.size(); ++j) {
            const EntityId b_id = ids[j];
            Entity* b_entity = scene.find_entity(b_id);
            BoxCollider* b_shape = collider(b_id);
            if (!b_entity || !b_shape) continue;
            Overlap hit{};
            if (!overlap(bounds(*a_entity, *a_shape), bounds(*b_entity, *b_shape), hit)) continue;
            Vec3 normal{};
            set_component(normal, hit.axis, hit.normal_sign);
            const bool trigger = a_shape->is_trigger || b_shape->is_trigger;
            found.push_back({a_id, b_id, normal, hit.depth, trigger});
            if (trigger) continue;

            RigidBody* a_body = body(a_id);
            RigidBody* b_body = body(b_id);
            const float inv_a = inverse_mass(a_body);
            const float inv_b = inverse_mass(b_body);
            const float total = inv_a + inv_b;
            if (total <= 0.0F) continue;

            const float correction = std::max(hit.depth - settings_.penetration_slop, 0.0F) *
                                     settings_.position_correction / total;
            a_entity->transform.position = a_entity->transform.position - normal * (correction * inv_a);
            b_entity->transform.position = b_entity->transform.position + normal * (correction * inv_b);

            const Vec3 va = a_body ? a_body->linear_velocity : Vec3{};
            const Vec3 vb = b_body ? b_body->linear_velocity : Vec3{};
            const Vec3 relative = vb - va;
            const float along_normal = Vec3::dot(relative, normal);
            if (along_normal >= 0.0F) continue;
            const float restitution = std::min(a_body ? a_body->restitution : 0.0F,
                                               b_body ? b_body->restitution : 0.0F);
            const float impulse_magnitude = -(1.0F + restitution) * along_normal / total;
            const Vec3 impulse = normal * impulse_magnitude;
            if (inv_a > 0.0F) a_body->linear_velocity = a_body->linear_velocity - impulse * inv_a;
            if (inv_b > 0.0F) b_body->linear_velocity = b_body->linear_velocity + impulse * inv_b;

            // Coulomb-style tangential impulse with a simple geometric-mean friction coefficient.
            const Vec3 updated_relative = (b_body ? b_body->linear_velocity : Vec3{}) -
                                          (a_body ? a_body->linear_velocity : Vec3{});
            Vec3 tangent = updated_relative - normal * Vec3::dot(updated_relative, normal);
            const float tangent_length = tangent.length();
            if (tangent_length > 1.0e-6F) {
                tangent = tangent / tangent_length;
                float jt = -Vec3::dot(updated_relative, tangent) / total;
                const float fa = a_body ? a_body->friction : 0.5F;
                const float fb = b_body ? b_body->friction : 0.5F;
                const float max_friction = impulse_magnitude * std::sqrt(fa * fb);
                jt = std::clamp(jt, -max_friction, max_friction);
                const Vec3 friction_impulse = tangent * jt;
                if (inv_a > 0.0F) a_body->linear_velocity = a_body->linear_velocity - friction_impulse * inv_a;
                if (inv_b > 0.0F) b_body->linear_velocity = b_body->linear_velocity + friction_impulse * inv_b;
            }
        }
    }
}

std::vector<PhysicsContact> PhysicsWorld::step(Scene& scene, float delta_time) {
    contacts_.clear();
    if (!std::isfinite(delta_time) || delta_time <= 0.0F) return contacts_;
    const float max_frame = settings_.fixed_time_step * static_cast<float>(settings_.max_substeps);
    float remaining = std::min(delta_time, max_frame);
    unsigned int substeps = 0;
    while (remaining > 1.0e-7F && substeps < settings_.max_substeps) {
        const float dt = std::min(remaining, settings_.fixed_time_step);
        simulate_substep(scene, dt, contacts_);
        remaining -= dt;
        ++substeps;
    }
    return contacts_;
}
const std::vector<PhysicsContact>& PhysicsWorld::contacts() const noexcept { return contacts_; }

} // namespace mo2
