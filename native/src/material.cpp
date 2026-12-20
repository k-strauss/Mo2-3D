#include "mo2/render/material.hpp"

#include <cmath>
#include <limits>

namespace mo2 {

bool is_valid_texture(const TextureData& texture) noexcept {
    if (texture.width == 0 || texture.height == 0) return false;
    const auto pixels = static_cast<std::uint64_t>(texture.width) * texture.height;
    if (pixels > std::numeric_limits<std::size_t>::max() / 4U) return false;
    return texture.rgba.size() == static_cast<std::size_t>(pixels * 4U);
}

bool is_valid_material(const PbrMaterial& material) noexcept {
    const auto finite = [](float value) { return std::isfinite(value); };
    for (const float value : material.base_color) {
        if (!finite(value) || value < 0.0F || value > 1.0F) return false;
    }
    for (const float value : material.emissive) {
        if (!finite(value) || value < 0.0F) return false;
    }
    const bool alpha_mode_valid =
        material.alpha_mode == PbrAlphaMode::Opaque ||
        material.alpha_mode == PbrAlphaMode::Mask ||
        material.alpha_mode == PbrAlphaMode::Blend;
    return alpha_mode_valid &&
           finite(material.metallic) && material.metallic >= 0.0F && material.metallic <= 1.0F &&
           finite(material.roughness) && material.roughness >= 0.04F && material.roughness <= 1.0F &&
           finite(material.opacity) && material.opacity >= 0.0F && material.opacity <= 1.0F &&
           finite(material.alpha_cutoff) && material.alpha_cutoff >= 0.0F && material.alpha_cutoff <= 1.0F &&
           finite(material.normal_scale) && material.normal_scale >= 0.0F &&
           finite(material.occlusion_strength) && material.occlusion_strength >= 0.0F &&
           material.occlusion_strength <= 1.0F &&
           finite(material.emissive_strength) && material.emissive_strength >= 0.0F;
}

} // namespace mo2
