#include "mo2/render/optimization.hpp"

#include <algorithm>
#include <cmath>
#include <map>

namespace mo2 {
namespace {
bool finite3(const std::array<float, 3>& v) noexcept {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}
}

bool is_valid_render_aabb(const RenderAabb& b) noexcept {
    return finite3(b.center) && finite3(b.extents) &&
        b.extents[0] >= 0.0F && b.extents[1] >= 0.0F && b.extents[2] >= 0.0F;
}

bool is_valid_render_frustum(const RenderFrustum& f) noexcept {
    for (const auto& p : f.planes) {
        if (!finite3(p.normal) || !std::isfinite(p.distance)) return false;
        const float n2 = p.normal[0]*p.normal[0] + p.normal[1]*p.normal[1] + p.normal[2]*p.normal[2];
        if (n2 <= 1.0e-12F) return false;
    }
    return true;
}

bool intersects(const RenderAabb& b, const FrustumPlane& p) noexcept {
    if (!is_valid_render_aabb(b) || !finite3(p.normal) || !std::isfinite(p.distance)) return false;
    const float projected = std::fabs(p.normal[0])*b.extents[0] +
        std::fabs(p.normal[1])*b.extents[1] + std::fabs(p.normal[2])*b.extents[2];
    const float signed_distance = p.normal[0]*b.center[0] +
        p.normal[1]*b.center[1] + p.normal[2]*b.center[2] + p.distance;
    return signed_distance + projected >= 0.0F;
}

bool is_visible(const RenderAabb& b, const RenderFrustum& f) noexcept {
    if (!is_valid_render_aabb(b) || !is_valid_render_frustum(f)) return false;
    return std::all_of(f.planes.begin(), f.planes.end(),
        [&b](const FrustumPlane& p) { return intersects(b, p); });
}

std::vector<RenderInstanceBatch> build_visible_instance_batches(
    std::span<const RenderInstance> instances, const RenderFrustum& frustum,
    RenderCullingStats* stats) {
    if (!is_valid_render_frustum(frustum)) throw std::invalid_argument("Invalid render frustum");
    RenderCullingStats local{};
    local.input_instances = instances.size();
    std::map<std::pair<std::uint64_t, std::uint64_t>, std::vector<RenderInstance>> grouped;
    for (const auto& instance : instances) {
        if (!instance.mesh || !is_valid_render_aabb(instance.world_bounds) ||
            !is_visible(instance.world_bounds, frustum)) {
            ++local.culled_instances;
            continue;
        }
        grouped[{instance.mesh.value, instance.material_key}].push_back(instance);
        ++local.visible_instances;
    }
    std::vector<RenderInstanceBatch> batches;
    batches.reserve(grouped.size());
    for (auto& [key, visible] : grouped) {
        batches.push_back({RenderMeshHandle{key.first}, key.second, std::move(visible)});
    }
    if (stats) *stats = local;
    return batches;
}
} // namespace mo2
