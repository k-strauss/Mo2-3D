#include "mo2/render/lighting.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace mo2 {
namespace {
bool finite(float v) noexcept { return std::isfinite(v); }
bool valid_color(const std::array<float,3>& c) noexcept {
    return finite(c[0]) && finite(c[1]) && finite(c[2]) &&
           c[0]>=0.0F && c[1]>=0.0F && c[2]>=0.0F;
}
}
bool is_valid_lighting(const LightingEnvironment& lighting) noexcept {
    if (!valid_color(lighting.ambient_color) ||
        lighting.directional_lights.size()>4 || lighting.point_lights.size()>8) return false;
    for (const auto& l:lighting.directional_lights) {
        if (!l.enabled) continue;
        const float len=l.direction[0]*l.direction[0]+l.direction[1]*l.direction[1]+l.direction[2]*l.direction[2];
        if (!valid_color(l.color) || !finite(l.intensity) || l.intensity<0.0F ||
            !finite(len) || len<1.0e-8F) return false;
    }
    for (const auto& l:lighting.point_lights) {
        if (!l.enabled) continue;
        if (!valid_color(l.color) || !finite(l.intensity) || l.intensity<0.0F ||
            !finite(l.range) || l.range<=0.0F ||
            !finite(l.position[0]) || !finite(l.position[1]) || !finite(l.position[2])) return false;
    }
    return true;
}
bool is_valid_shadow_map(const ShadowMap& shadow) noexcept {
    if (!shadow.enabled) return true;
    if (shadow.depth_texture==0 || !finite(shadow.bias) || shadow.bias<0.0F || shadow.bias>0.1F) return false;
    for(float v:shadow.light_view_projection) if(!finite(v)) return false;
    return true;
}

bool is_valid_shadow_settings(const ShadowSettings& s) noexcept {
    const bool filter_valid = s.filter == ShadowFilter::Hard ||
                              s.filter == ShadowFilter::Pcf3x3 ||
                              s.filter == ShadowFilter::Pcf5x5;
    return s.map_resolution >= 128 && s.map_resolution <= 16384 &&
           (s.map_resolution & (s.map_resolution - 1U)) == 0U &&
           s.cascade_count >= 1 && s.cascade_count <= 4 &&
           finite(s.camera_near) && finite(s.camera_far) &&
           s.camera_near > 0.0F && s.camera_far > s.camera_near &&
           finite(s.split_lambda) && s.split_lambda >= 0.0F && s.split_lambda <= 1.0F &&
           finite(s.depth_bias) && s.depth_bias >= 0.0F && s.depth_bias <= 0.1F &&
           filter_valid;
}

ShadowCascadeSet make_shadow_cascades(const ShadowSettings& s) {
    if (!is_valid_shadow_settings(s)) {
        throw std::invalid_argument("Invalid cascaded shadow settings");
    }
    ShadowCascadeSet result;
    result.split_depths.reserve(static_cast<std::size_t>(s.cascade_count) + 1U);
    result.split_depths.push_back(s.camera_near);
    const float near_plane = s.camera_near;
    const float far_plane = s.camera_far;
    for (std::uint32_t i = 1; i < s.cascade_count; ++i) {
        const float fraction = static_cast<float>(i) / static_cast<float>(s.cascade_count);
        const float logarithmic = near_plane * std::pow(far_plane / near_plane, fraction);
        const float uniform = near_plane + (far_plane - near_plane) * fraction;
        result.split_depths.push_back(s.split_lambda * logarithmic +
                                      (1.0F - s.split_lambda) * uniform);
    }
    result.split_depths.push_back(far_plane);
    return result;
}

float point_light_attenuation(float distance, float range) noexcept {
    if (!finite(distance) || !finite(range) || distance < 0.0F || range <= 0.0F || distance >= range) {
        return 0.0F;
    }
    const float normalized = distance / range;
    const float edge = std::clamp(1.0F - normalized * normalized * normalized * normalized, 0.0F, 1.0F);
    const float smooth_range = edge * edge;
    const float safe_distance = std::max(distance, 0.01F);
    return smooth_range / (safe_distance * safe_distance);
}
} // namespace mo2
