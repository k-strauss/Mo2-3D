#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mo2 {

struct DirectionalLight {
    std::array<float, 3> direction{0.0F, -1.0F, 0.0F};
    std::array<float, 3> color{1.0F, 1.0F, 1.0F};
    float intensity{1.0F};
    bool enabled{true};
};

struct PointLight {
    std::array<float, 3> position{0.0F, 0.0F, 0.0F};
    std::array<float, 3> color{1.0F, 1.0F, 1.0F};
    float intensity{1.0F};
    float range{10.0F};
    bool enabled{true};
};

struct LightingEnvironment {
    std::array<float, 3> ambient_color{0.18F, 0.18F, 0.18F};
    std::vector<DirectionalLight> directional_lights;
    std::vector<PointLight> point_lights;
};

struct ShadowMap {
    // Depth texture allocated/rendered by the host OpenGL application.
    std::uint32_t depth_texture{0};
    std::array<float, 16> light_view_projection{};
    float bias{0.0015F};
    bool enabled{false};
};

// Cascaded shadow-map configuration. Splits are generated in camera view-space.
enum class ShadowFilter : std::uint8_t { Hard, Pcf3x3, Pcf5x5 };

struct ShadowSettings {
    std::uint32_t map_resolution{2048};
    std::uint32_t cascade_count{4};
    float camera_near{0.1F};
    float camera_far{1000.0F};
    float split_lambda{0.65F}; // 0 = uniform, 1 = logarithmic
    float depth_bias{0.0015F};
    ShadowFilter filter{ShadowFilter::Pcf3x3};
};

struct ShadowCascadeSet {
    std::vector<float> split_depths; // Includes near and far endpoints.
};

bool is_valid_lighting(const LightingEnvironment& lighting) noexcept;
bool is_valid_shadow_map(const ShadowMap& shadow) noexcept;
bool is_valid_shadow_settings(const ShadowSettings& settings) noexcept;
ShadowCascadeSet make_shadow_cascades(const ShadowSettings& settings);

// Smooth finite-range attenuation multiplied by inverse-square falloff.
// Returns zero outside range or for invalid inputs.
float point_light_attenuation(float distance, float range) noexcept;

} // namespace mo2
