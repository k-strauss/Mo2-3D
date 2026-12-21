#include "mo2/animation/gpu_skinning.hpp"

#include <cmath>

namespace mo2 {
namespace {
bool finite_matrix(const Mat4& matrix) noexcept {
    for (float value : matrix.values) {
        if (!std::isfinite(value)) return false;
    }
    return true;
}
}

bool build_gpu_skinning_palette(const SkeletalPose& pose,
                                const GpuSkinningLimits& limits,
                                GpuSkinningPalette& destination) noexcept {
    destination.matrices.clear();
    if (pose.skin_matrices.empty() || limits.maximum_bones == 0 ||
        pose.skin_matrices.size() > limits.maximum_bones) {
        return false;
    }
    for (const Mat4& matrix : pose.skin_matrices) {
        if (!finite_matrix(matrix)) return false;
    }
    destination.matrices = pose.skin_matrices;
    return true;
}

bool validate_gpu_skinning_mesh(const MeshData& mesh,
                                const GpuSkinningPalette& palette) noexcept {
    if (!is_valid_mesh(mesh) || palette.empty()) return false;
    for (const RenderVertex& vertex : mesh.vertices) {
        float total_weight = 0.0F;
        for (std::size_t i = 0; i < 4; ++i) {
            const float weight = vertex.bone_weights[i];
            if (!std::isfinite(weight) || weight < 0.0F) return false;
            if (weight > 0.0F && vertex.bone_indices[i] >= palette.bone_count()) return false;
            total_weight += weight;
        }
        if (!std::isfinite(total_weight)) return false;
    }
    return true;
}

} // namespace mo2
