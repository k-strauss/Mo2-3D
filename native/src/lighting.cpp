#include "mo2/render/lighting.hpp"

#include <cmath>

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
        const float len=l.direction[0]*l.direction[0]+l.direction[1]*l.direction[1]+l.direction[2]*l.direction[2];
        if (!valid_color(l.color) || !finite(l.intensity) || l.intensity<0.0F ||
            !finite(len) || len<1.0e-8F) return false;
    }
    for (const auto& l:lighting.point_lights) {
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
} // namespace mo2
