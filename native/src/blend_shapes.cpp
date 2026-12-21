#include "mo2/animation/blend_shapes.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

namespace mo2 {
namespace {
constexpr std::size_t maximum_blend_shape_targets = 256;
constexpr float normal_epsilon = 1.0e-8F;

bool finite_vec3(const Vec3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.z);
}

bool valid_targets(const std::vector<BlendShapeTarget>& targets,
                   std::size_t vertex_count) noexcept {
    if (targets.size() > maximum_blend_shape_targets) return false;
    std::unordered_set<std::string> names;
    for (const auto& target : targets) {
        if (!is_valid_blend_shape_target(target, vertex_count) ||
            !names.insert(target.name).second) {
            return false;
        }
    }
    return true;
}
} // namespace

bool is_valid_blend_shape_target(const BlendShapeTarget& target,
                                 std::size_t vertex_count) noexcept {
    if (target.name.empty() || vertex_count == 0 ||
        target.deltas.size() != vertex_count ||
        !std::isfinite(target.minimum_weight) ||
        !std::isfinite(target.maximum_weight) ||
        target.minimum_weight > target.maximum_weight) {
        return false;
    }
    for (const auto& delta : target.deltas) {
        if (!finite_vec3(delta.position) || !finite_vec3(delta.normal)) return false;
    }
    return true;
}

bool apply_blend_shapes(const MeshData& source,
                        const std::vector<BlendShapeTarget>& targets,
                        const std::vector<float>& weights,
                        MeshData& destination) noexcept {
    if (!is_valid_mesh(source) || targets.size() != weights.size() ||
        !valid_targets(targets, source.vertices.size())) {
        return false;
    }
    for (std::size_t i = 0; i < targets.size(); ++i) {
        if (!std::isfinite(weights[i]) ||
            weights[i] < targets[i].minimum_weight ||
            weights[i] > targets[i].maximum_weight) {
            return false;
        }
    }

    destination = source;
    for (std::size_t vertex_index = 0;
         vertex_index < destination.vertices.size(); ++vertex_index) {
        auto& vertex = destination.vertices[vertex_index];
        Vec3 position{vertex.position[0], vertex.position[1], vertex.position[2]};
        Vec3 normal{vertex.normal[0], vertex.normal[1], vertex.normal[2]};

        for (std::size_t target_index = 0; target_index < targets.size(); ++target_index) {
            const float weight = weights[target_index];
            if (weight == 0.0F) continue;
            const auto& delta = targets[target_index].deltas[vertex_index];
            position = position + delta.position * weight;
            normal = normal + delta.normal * weight;
        }

        if (!finite_vec3(position) || !finite_vec3(normal)) return false;
        vertex.position[0] = position.x;
        vertex.position[1] = position.y;
        vertex.position[2] = position.z;
        const float normal_length = normal.length();
        if (normal_length > normal_epsilon) {
            normal = normal / normal_length;
            vertex.normal[0] = normal.x;
            vertex.normal[1] = normal.y;
            vertex.normal[2] = normal.z;
        }
    }
    return true;
}

bool BlendShapeController::set_targets(std::vector<BlendShapeTarget> targets,
                                       std::size_t vertex_count) noexcept {
    if (!valid_targets(targets, vertex_count)) return false;
    std::vector<float> new_weights;
    new_weights.reserve(targets.size());
    for (const auto& target : targets) {
        if (target.minimum_weight > 0.0F || target.maximum_weight < 0.0F) {
            new_weights.push_back(std::clamp(0.0F, target.minimum_weight,
                                             target.maximum_weight));
        } else {
            new_weights.push_back(0.0F);
        }
    }
    targets_ = std::move(targets);
    weights_ = std::move(new_weights);
    vertex_count_ = vertex_count;
    return true;
}

bool BlendShapeController::set_weight(const std::string& target_name,
                                      float weight) noexcept {
    if (!std::isfinite(weight)) return false;
    for (std::size_t i = 0; i < targets_.size(); ++i) {
        if (targets_[i].name != target_name) continue;
        if (weight < targets_[i].minimum_weight ||
            weight > targets_[i].maximum_weight) return false;
        weights_[i] = weight;
        return true;
    }
    return false;
}

bool BlendShapeController::get_weight(const std::string& target_name,
                                      float& weight) const noexcept {
    for (std::size_t i = 0; i < targets_.size(); ++i) {
        if (targets_[i].name == target_name) {
            weight = weights_[i];
            return true;
        }
    }
    return false;
}

void BlendShapeController::reset_weights() noexcept {
    std::fill(weights_.begin(), weights_.end(), 0.0F);
    for (std::size_t i = 0; i < targets_.size(); ++i) {
        if (weights_[i] < targets_[i].minimum_weight ||
            weights_[i] > targets_[i].maximum_weight) {
            weights_[i] = std::clamp(0.0F, targets_[i].minimum_weight,
                                     targets_[i].maximum_weight);
        }
    }
}

bool BlendShapeController::apply(const MeshData& source,
                                 MeshData& destination) const noexcept {
    if (source.vertices.size() != vertex_count_) return false;
    return apply_blend_shapes(source, targets_, weights_, destination);
}

std::size_t BlendShapeController::target_count() const noexcept {
    return targets_.size();
}

std::size_t BlendShapeController::vertex_count() const noexcept {
    return vertex_count_;
}

} // namespace mo2
