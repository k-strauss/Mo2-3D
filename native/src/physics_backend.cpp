#include "mo2/physics/physics_backend.hpp"

#include <cmath>
#include <utility>

namespace mo2 {
namespace {
bool finite_vector(const Vec3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
}

bool is_valid_physics_world_descriptor(const PhysicsWorldDescriptor& value,
                                       std::string* error) {
    if (!finite_vector(value.simulation.gravity)) {
        set_error(error, "Physics gravity must contain finite values.");
        return false;
    }
    if (!std::isfinite(value.simulation.fixed_time_step) ||
        value.simulation.fixed_time_step <= 0.0F ||
        value.simulation.fixed_time_step > 0.25F) {
        set_error(error, "Physics fixed time step must be in (0, 0.25].");
        return false;
    }
    if (value.simulation.max_substeps == 0 || value.simulation.max_substeps > 1024) {
        set_error(error, "Physics max_substeps must be between 1 and 1024.");
        return false;
    }
    if (!std::isfinite(value.simulation.position_correction) ||
        value.simulation.position_correction < 0.0F ||
        value.simulation.position_correction > 1.0F ||
        !std::isfinite(value.simulation.penetration_slop) ||
        value.simulation.penetration_slop < 0.0F) {
        set_error(error, "Physics correction and penetration slop are outside valid ranges.");
        return false;
    }
    if (value.solver_iterations == 0 || value.solver_iterations > 256) {
        set_error(error, "Physics solver_iterations must be between 1 and 256.");
        return false;
    }
    if (value.maximum_bodies == 0 || value.maximum_contacts == 0) {
        set_error(error, "Physics body and contact limits must be greater than zero.");
        return false;
    }
    if (value.simulation.dimension != PhysicsDimension::TwoD &&
        value.simulation.dimension != PhysicsDimension::ThreeD) {
        set_error(error, "Unknown physics dimension.");
        return false;
    }
    if (error) error->clear();
    return true;
}

PhysicsBackendKind BuiltinPhysicsBackend::backend_kind() const noexcept {
    return PhysicsBackendKind::Builtin;
}

PhysicsBackendCapabilities BuiltinPhysicsBackend::capabilities() const noexcept {
    return {true, true, true, true, false, false, false, false, false};
}

bool BuiltinPhysicsBackend::initialized() const noexcept {
    return static_cast<bool>(world_);
}

bool BuiltinPhysicsBackend::initialize(const PhysicsWorldDescriptor& descriptor,
                                       std::string* error) {
    if (!is_valid_physics_world_descriptor(descriptor, error)) return false;
    world_ = std::make_unique<PhysicsWorld>(descriptor.simulation);
    return true;
}

void BuiltinPhysicsBackend::shutdown() noexcept {
    world_.reset();
    last_contacts_.clear();
}

const std::vector<PhysicsContact>& BuiltinPhysicsBackend::step(Scene& scene,
                                                                float delta_time) {
    if (!world_) {
        last_contacts_.clear();
        return last_contacts_;
    }
    last_contacts_ = world_->step(scene, delta_time);
    return last_contacts_;
}

PhysicsWorld* BuiltinPhysicsBackend::world() noexcept { return world_.get(); }
const PhysicsWorld* BuiltinPhysicsBackend::world() const noexcept { return world_.get(); }

} // namespace mo2
