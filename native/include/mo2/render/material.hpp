#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mo2 {

struct TextureData {
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::vector<std::uint8_t> rgba;
};

bool is_valid_texture(const TextureData& texture) noexcept;

enum class PbrAlphaMode : std::uint8_t { Opaque, Mask, Blend };

struct PbrMaterial {
    // Linear RGBA base colour.
    float base_color[4]{1.0F, 1.0F, 1.0F, 1.0F};
    float metallic{0.0F};
    float roughness{0.5F};
    float emissive[3]{0.0F, 0.0F, 0.0F};
    float opacity{1.0F};
    bool use_albedo_texture{false};

    // Additional glTF-style PBR controls. Defaults preserve the legacy material.
    PbrAlphaMode alpha_mode{PbrAlphaMode::Opaque};
    float alpha_cutoff{0.5F};
    float normal_scale{1.0F};
    float occlusion_strength{1.0F};
    float emissive_strength{1.0F};
    bool double_sided{false};
    bool unlit{false};
};

bool is_valid_material(const PbrMaterial& material) noexcept;

struct GpuTexture {
    std::uint32_t handle{0};
    std::uint32_t width{0};
    std::uint32_t height{0};
    bool valid() const noexcept { return handle != 0 && width != 0 && height != 0; }
};

} // namespace mo2
