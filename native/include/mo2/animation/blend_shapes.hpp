#pragma once

#include "mo2/core/math.hpp"
#include "mo2/render/render_types.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace mo2 {

struct BlendShapeDelta {
    Vec3 position{};
    Vec3 normal{};
};

struct BlendShapeTarget {
    std::string name;
    float minimum_weight{0.0F};
    float maximum_weight{1.0F};
    std::vector<BlendShapeDelta> deltas;
};

bool is_valid_blend_shape_target(const BlendShapeTarget& target,
                                 std::size_t vertex_count) noexcept;

// Applies one weight per target, in target order. Every weight must be finite
// and inside that target's declared range. The source mesh is never modified.
bool apply_blend_shapes(const MeshData& source,
                        const std::vector<BlendShapeTarget>& targets,
                        const std::vector<float>& weights,
                        MeshData& destination) noexcept;

class BlendShapeController {
public:
    bool set_targets(std::vector<BlendShapeTarget> targets,
                     std::size_t vertex_count) noexcept;
    bool set_weight(const std::string& target_name, float weight) noexcept;
    bool get_weight(const std::string& target_name, float& weight) const noexcept;
    void reset_weights() noexcept;
    bool apply(const MeshData& source, MeshData& destination) const noexcept;

    std::size_t target_count() const noexcept;
    std::size_t vertex_count() const noexcept;

private:
    std::vector<BlendShapeTarget> targets_;
    std::vector<float> weights_;
    std::size_t vertex_count_{0};
};

} // namespace mo2
