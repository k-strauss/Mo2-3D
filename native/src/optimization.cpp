#include "mo2/render/optimization.hpp"

#include <algorithm>

namespace mo2 {

bool is_valid_render_aabb(const RenderAabb& bounds) noexcept {
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (!std::isfinite(bounds.center[axis]) ||
            !std::isfinite(bounds.extents[axis]) ||
            bounds.extents[axis] < 0.0F) return false;
    }
    return true;
}

bool is_valid_render_frustum(const RenderFrustum& frustum) noexcept {
    for (const auto& plane : frustum.planes) {
        float length_squared = 0.0F;
        for (float component : plane.normal) {
            if (!std::isfinite(component)) return false;
            length_squared += component * component;
        }
        if (!std::isfinite(plane.distance) || !std::isfinite(length_squared) ||
            length_squared <= 1.0e-12F) return false;
    }
    return true;
}

bool intersects(const RenderAabb& bounds, const FrustumPlane& plane) noexcept {
    if (!is_valid_render_aabb(bounds) || !std::isfinite(plane.distance)) return false;
    float signed_center_distance = plane.distance;
    float projected_radius = 0.0F;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (!std::isfinite(plane.normal[axis])) return false;
        signed_center_distance += plane.normal[axis] * bounds.center[axis];
        projected_radius += std::fabs(plane.normal[axis]) * bounds.extents[axis];
    }
    return std::isfinite(signed_center_distance) && std::isfinite(projected_radius) &&
           signed_center_distance + projected_radius >= 0.0F;
}

bool is_visible(const RenderAabb& bounds, const RenderFrustum& frustum) noexcept {
    if (!is_valid_render_aabb(bounds) || !is_valid_render_frustum(frustum)) return false;
    for (const auto& plane : frustum.planes) {
        if (!intersects(bounds, plane)) return false;
    }
    return true;
}

std::vector<RenderInstanceBatch> build_visible_instance_batches(
    std::span<const RenderInstance> instances,
    const RenderFrustum& frustum,
    RenderCullingStats* stats) {
    if (!is_valid_render_frustum(frustum)) {
        throw std::invalid_argument("Le frustum de rendu contient un plan invalide.");
    }

    using BatchKey = std::pair<std::uint64_t, std::uint64_t>;
    std::map<BatchKey, RenderInstanceBatch> grouped;
    RenderCullingStats local_stats;
    local_stats.input_instances = instances.size();

    for (const auto& instance : instances) {
        if (!instance.mesh || !is_valid_render_aabb(instance.world_bounds) ||
            !is_visible(instance.world_bounds, frustum)) {
            ++local_stats.culled_instances;
            continue;
        }

        const BatchKey key{instance.mesh.value, instance.material_key};
        auto [it, inserted] = grouped.try_emplace(key);
        if (inserted) {
            it->second.mesh = instance.mesh;
            it->second.material_key = instance.material_key;
        }
        it->second.instances.push_back(instance);
        ++local_stats.visible_instances;
    }

    std::vector<RenderInstanceBatch> batches;
    batches.reserve(grouped.size());
    for (auto& entry : grouped) batches.push_back(std::move(entry.second));
    if (stats) *stats = local_stats;
    return batches;
}

} // namespace mo2
