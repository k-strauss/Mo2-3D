#pragma once

#include "mo2/render/render_backend.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace mo2 {

// Bounds expressed in world space. Plane normals need not be normalized.
struct RenderAabb {
    std::array<float, 3> center{0.0F, 0.0F, 0.0F};
    std::array<float, 3> extents{0.5F, 0.5F, 0.5F};
};

struct FrustumPlane {
    std::array<float, 3> normal{0.0F, 0.0F, 1.0F};
    float distance{0.0F}; // inside when dot(normal, point) + distance >= 0
};

struct RenderFrustum {
    std::array<FrustumPlane, 6> planes{};
};

bool is_valid_render_aabb(const RenderAabb& bounds) noexcept;
bool is_valid_render_frustum(const RenderFrustum& frustum) noexcept;
bool intersects(const RenderAabb& bounds, const FrustumPlane& plane) noexcept;
bool is_visible(const RenderAabb& bounds, const RenderFrustum& frustum) noexcept;

struct RenderInstance {
    RenderMeshHandle mesh{};
    std::uint64_t material_key{0};
    std::array<float, 16> transform{
        1.0F, 0.0F, 0.0F, 0.0F,
        0.0F, 1.0F, 0.0F, 0.0F,
        0.0F, 0.0F, 1.0F, 0.0F,
        0.0F, 0.0F, 0.0F, 1.0F
    };
    RenderAabb world_bounds{};
};

struct RenderInstanceBatch {
    RenderMeshHandle mesh{};
    std::uint64_t material_key{0};
    std::vector<RenderInstance> instances;
};

struct RenderCullingStats {
    std::size_t input_instances{0};
    std::size_t visible_instances{0};
    std::size_t culled_instances{0};
};

// CPU-side preparation only: groups visible instances by mesh/material.
// The caller remains responsible for uploading instance data and issuing GPU draws.
std::vector<RenderInstanceBatch> build_visible_instance_batches(
    std::span<const RenderInstance> instances,
    const RenderFrustum& frustum,
    RenderCullingStats* stats = nullptr);

} // namespace mo2
