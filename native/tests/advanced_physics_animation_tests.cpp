#include "mo2/animation/blend_shapes.hpp"
#include "mo2/animation/gpu_skinning.hpp"
#include "mo2/animation/inverse_kinematics.hpp"
#include "mo2/animation/skeletal_animation.hpp"
#include "mo2/physics/physics_world.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

namespace {
bool near(float a, float b, float epsilon = 0.002F) {
    return std::fabs(a - b) <= epsilon;
}

mo2::MeshData triangle() {
    mo2::MeshData mesh;
    mesh.vertices.resize(3);
    mesh.indices = {0, 1, 2};
    for (auto& vertex : mesh.vertices) {
        vertex.normal[2] = 1.0F;
        vertex.bone_indices[0] = 0;
        vertex.bone_weights[0] = 1.0F;
    }
    return mesh;
}
}

int main() {
    // Physics regression: static/dynamic contact, fixed-step behavior and triggers.
    mo2::Scene scene;
    const auto floor = scene.create_entity("Floor");
    const auto falling = scene.create_entity("FallingBody");
    scene.find_entity(falling)->transform.position = {0.0F, 0.4F, 0.0F};

    mo2::PhysicsWorld world;
    mo2::RigidBody fixed_body;
    fixed_body.type = mo2::BodyType::Static;
    assert(world.add_body(floor, fixed_body, {{4.0F, 0.5F, 4.0F}}));

    mo2::RigidBody dynamic_body;
    dynamic_body.mass = 2.0F;
    assert(world.add_body(falling, dynamic_body, {{0.5F, 0.5F, 0.5F}}));
    const auto contacts = world.step(scene, 1.0F / 60.0F);
    assert(!contacts.empty());
    assert(contacts.front().entity_a == floor);
    assert(contacts.front().entity_b == falling);
    assert(world.body(falling) != nullptr);
    assert(!world.step(scene, std::numeric_limits<float>::quiet_NaN()).size());

    // A second independent world verifies 2D mode keeps bodies on the XY plane.
    mo2::PhysicsSettings settings;
    settings.dimension = mo2::PhysicsDimension::TwoD;
    mo2::PhysicsWorld world_2d(settings);
    const auto sprite = scene.create_entity("Sprite");
    scene.find_entity(sprite)->transform.position = {0.0F, 2.0F, 7.0F};
    assert(world_2d.add_body(sprite));
    world_2d.step(scene, 1.0F / 60.0F);
    assert(near(scene.find_entity(sprite)->transform.position.z, 0.0F));

    // Animation regression: skeleton, clip sampling, CPU skinning and GPU palette contract.
    mo2::Skeleton skeleton;
    mo2::Bone root;
    root.name = "Root";
    mo2::Bone child;
    child.name = "Child";
    child.parent_index = 0;
    skeleton.bones = {root, child};
    assert(skeleton.valid());

    mo2::AnimationClip clip;
    clip.name = "Move";
    clip.duration_ticks = 10.0;
    clip.ticks_per_second = 10.0;
    clip.looping = false;
    mo2::BoneAnimationTrack root_track;
    root_track.bone_index = 0;
    root_track.translations = {{0.0, {0, 0, 0}}, {10.0, {2, 0, 0}}};
    clip.tracks = {root_track};
    assert(clip.valid(skeleton.bones.size()));

    mo2::SkeletalAnimator animator;
    assert(animator.set_model(skeleton, {clip}));
    assert(animator.play("Move"));
    animator.update(0.5F);
    assert(animator.pose().valid());
    assert(near(animator.pose().skin_matrices[0].at(0, 3), 1.0F));
    mo2::MeshData source = triangle();
    mo2::MeshData skinned;
    assert(mo2::skin_mesh(source, animator.pose(), skinned));
    assert(near(skinned.vertices[0].position[0], 1.0F));

    mo2::GpuSkinningPalette palette;
    assert(mo2::build_gpu_skinning_palette(animator.pose(), {128}, palette));
    assert(mo2::validate_gpu_skinning_mesh(source, palette));
    assert(!mo2::build_gpu_skinning_palette(animator.pose(), {1}, palette));
    assert(palette.empty());

    // IK regression: reachable target converges while preserving segment lengths.
    mo2::FabrikResult ik;
    const std::vector<mo2::Vec3> chain{{0, 0, 0}, {1, 0, 0}, {2, 0, 0}};
    assert(mo2::solve_fabrik(chain, {1, 1, 0}, {}, ik));
    assert(ik.converged);
    assert(near(ik.target_error, 0.0F));
    assert(near((ik.joints[1] - ik.joints[0]).length(), 1.0F));
    assert(near((ik.joints[2] - ik.joints[1]).length(), 1.0F));

    // Morph regression: weighted blend shape changes a copy, not the source mesh.
    mo2::BlendShapeTarget morph;
    morph.name = "Raise";
    morph.deltas.resize(3);
    morph.deltas[0].position = {0, 0.5F, 0};
    mo2::MeshData morphed;
    assert(mo2::apply_blend_shapes(source, {morph}, {1.0F}, morphed));
    assert(near(morphed.vertices[0].position[1], 0.5F));
    assert(near(source.vertices[0].position[1], 0.0F));
    assert(!mo2::apply_blend_shapes(source, {morph}, {2.0F}, morphed));

    return 0;
}
