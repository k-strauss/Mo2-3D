#include "mo2/physics/physics_backend.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <string>

int main() {
    mo2::PhysicsWorldDescriptor descriptor;
    std::string error;
    assert(mo2::is_valid_physics_world_descriptor(descriptor, &error));
    assert(error.empty());

    descriptor.simulation.fixed_time_step = 0.0F;
    assert(!mo2::is_valid_physics_world_descriptor(descriptor, &error));
    assert(!error.empty());
    descriptor = {};
    descriptor.solver_iterations = 0;
    assert(!mo2::is_valid_physics_world_descriptor(descriptor));
    descriptor = {};
    descriptor.maximum_bodies = 0;
    assert(!mo2::is_valid_physics_world_descriptor(descriptor));
    descriptor = {};
    descriptor.simulation.gravity.x = std::numeric_limits<float>::infinity();
    assert(!mo2::is_valid_physics_world_descriptor(descriptor));

    mo2::BuiltinPhysicsBackend backend;
    assert(backend.backend_kind() == mo2::PhysicsBackendKind::Builtin);
    assert(!backend.initialized());
    const auto capabilities = backend.capabilities();
    assert(capabilities.rigid_bodies && capabilities.triggers);
    assert(!capabilities.joints && !capabilities.cloth && !capabilities.vehicles);
    assert(backend.initialize({}, &error));
    assert(backend.initialized());
    assert(backend.world() != nullptr);

    mo2::Scene scene;
    const auto& contacts = backend.step(scene, 1.0F / 60.0F);
    assert(contacts.empty());
    backend.shutdown();
    assert(!backend.initialized());
    assert(backend.world() == nullptr);
    assert(backend.step(scene, 1.0F / 60.0F).empty());
    return 0;
}
