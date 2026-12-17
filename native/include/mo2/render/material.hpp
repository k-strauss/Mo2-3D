#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mo2 {

// CPU-side RGBA8 texture. Decoders (PNG/JPEG/etc.) can populate this structure.
struct TextureData {
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::vector<std::uint8_t> rgba;
};

bool is_valid_texture(const TextureData& texture) noexcept;

struct PbrMaterial {
    // Linear RGBA base colour.
    float base_color[4]{1.0F, 1.0F, 1.0F, 1.0F};
    float metallic{0.0F};
    float roughness{0.5F};
    float emissive[3]{0.0F, 0.0F, 0.0F};
    float opacity{1.0F};
    bool use_albedo_texture{false};
};

bool is_valid_material(const PbrMaterial& material) noexcept;

struct GpuTexture {
    std::uint32_t handle{0};
    std::uint32_t width{0};
    std::uint32_t height{0};

    bool valid() const noexcept { return handle != 0 && width != 0 && height != 0; }
};

} // namespace mo2
