#include "mo2/animation/gpu_skinning.hpp"

#include <cassert>
#include <cmath>
#include <limits>

int main() {
    mo2::SkeletalPose pose;
    pose.skin_matrices = {mo2::Mat4::identity(), mo2::Mat4::translation({2.0F, 0.0F, 0.0F})};

    mo2::GpuSkinningPalette palette;
    assert(mo2::build_gpu_skinning_palette(pose, {2}, palette));
    assert(palette.bone_count() == 2);
    assert(palette.matrices[1].at(0, 3) == 2.0F);
    assert(!mo2::build_gpu_skinning_palette(pose, {1}, palette));
    assert(palette.empty());

    assert(mo2::build_gpu_skinning_palette(pose, {2}, palette));
    mo2::MeshData mesh;
    mesh.vertices.resize(3);
    mesh.indices = {0, 1, 2};
    mesh.vertices[0].bone_indices[0] = 1;
    mesh.vertices[0].bone_weights[0] = 1.0F;
    assert(mo2::validate_gpu_skinning_mesh(mesh, palette));

    mesh.vertices[0].bone_indices[0] = 2;
    assert(!mo2::validate_gpu_skinning_mesh(mesh, palette));
    mesh.vertices[0].bone_indices[0] = 0;
    mesh.vertices[0].bone_weights[0] = -0.5F;
    assert(!mo2::validate_gpu_skinning_mesh(mesh, palette));
    mesh.vertices[0].bone_weights[0] = std::numeric_limits<float>::quiet_NaN();
    assert(!mo2::validate_gpu_skinning_mesh(mesh, palette));

    pose.skin_matrices[0].at(0, 0) = std::numeric_limits<float>::infinity();
    assert(!mo2::build_gpu_skinning_palette(pose, {2}, palette));
    assert(palette.empty());
    return 0;
}
