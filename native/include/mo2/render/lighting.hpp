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

bool is_valid_lighting(const LightingEnvironment& lighting) noexcept;
bool is_valid_shadow_map(const ShadowMap& shadow) noexcept;

} // namespace mo2
