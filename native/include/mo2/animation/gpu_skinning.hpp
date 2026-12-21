#pragma once

#include "mo2/animation/skeletal_animation.hpp"

#include <cstddef>
#include <vector>

namespace mo2 {

struct GpuSkinningLimits {
    std::size_t maximum_bones{128};
};

// CPU-side upload description. Mat4 uses column-major storage, matching GLSL mat4.
struct GpuSkinningPalette {
    std::vector<Mat4> matrices;
    std::size_t bone_count() const noexcept { return matrices.size(); }
    bool empty() const noexcept { return matrices.empty(); }
};

// Copies a validated pose into a bounded palette suitable for a GPU uniform buffer.
// This does not allocate or upload a GPU resource.
bool build_gpu_skinning_palette(const SkeletalPose& pose,
                                const GpuSkinningLimits& limits,
                                GpuSkinningPalette& destination) noexcept;

// Checks that all weighted vertex influences reference the supplied palette.
bool validate_gpu_skinning_mesh(const MeshData& mesh,
                                const GpuSkinningPalette& palette) noexcept;

} // namespace mo2
