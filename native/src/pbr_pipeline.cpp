#include "mo2/render/pbr_pipeline.hpp"

namespace mo2 {

PbrShaderFeatures make_pbr_shader_features(
    const PbrMaterial& material, const PbrTextureBindings& textures) noexcept {
    return {
        material.use_albedo_texture || textures.base_color != 0,
        textures.metallic_roughness != 0,
        textures.normal != 0,
        textures.occlusion != 0,
        textures.emissive != 0,
        material.alpha_mode == PbrAlphaMode::Mask,
        material.alpha_mode == PbrAlphaMode::Blend,
        material.double_sided,
        material.unlit
    };
}

std::uint32_t pbr_shader_feature_mask(const PbrShaderFeatures& f) noexcept {
    return (f.base_color_texture ? 1U << 0U : 0U) |
           (f.metallic_roughness_texture ? 1U << 1U : 0U) |
           (f.normal_texture ? 1U << 2U : 0U) |
           (f.occlusion_texture ? 1U << 3U : 0U) |
           (f.emissive_texture ? 1U << 4U : 0U) |
           (f.alpha_mask ? 1U << 5U : 0U) |
           (f.alpha_blend ? 1U << 6U : 0U) |
           (f.double_sided ? 1U << 7U : 0U) |
           (f.unlit ? 1U << 8U : 0U);
}

} // namespace mo2
