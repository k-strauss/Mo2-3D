#pragma once

#include "mo2/render/material.hpp"

#include <cstdint>

namespace mo2 {

// Opaque backend texture identifiers. Zero means that the slot is unbound.
struct PbrTextureBindings {
    std::uint64_t base_color{0};
    std::uint64_t metallic_roughness{0};
    std::uint64_t normal{0};
    std::uint64_t occlusion{0};
    std::uint64_t emissive{0};
};

// Immutable feature description used by backends to select/cache shader variants.
// It does not compile or load shaders by itself.
struct PbrShaderFeatures {
    bool base_color_texture{false};
    bool metallic_roughness_texture{false};
    bool normal_texture{false};
    bool occlusion_texture{false};
    bool emissive_texture{false};
    bool alpha_mask{false};
    bool alpha_blend{false};
    bool double_sided{false};
    bool unlit{false};

    friend bool operator==(const PbrShaderFeatures&, const PbrShaderFeatures&) = default;
};

PbrShaderFeatures make_pbr_shader_features(
    const PbrMaterial& material,
    const PbrTextureBindings& textures = {}) noexcept;

std::uint32_t pbr_shader_feature_mask(const PbrShaderFeatures& features) noexcept;

} // namespace mo2
