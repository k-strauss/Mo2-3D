#include "mo2/animation/inverse_kinematics.hpp"

#include <cmath>

namespace mo2 {
namespace {
bool finite_vec3(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
}

bool solve_fabrik(const std::vector<Vec3>& initial_joints,
                  const Vec3& target,
                  const FabrikSettings& settings,
                  FabrikResult& result) {
    result = {};
    if (initial_joints.size() < 2 || !finite_vec3(target) ||
        settings.maximum_iterations == 0 || settings.maximum_iterations > 256 ||
        !std::isfinite(settings.tolerance) || settings.tolerance <= 0.0F) {
        return false;
    }

    std::vector<float> lengths;
    lengths.reserve(initial_joints.size() - 1);
    float total_length = 0.0F;
    for (std::size_t i = 0; i < initial_joints.size(); ++i) {
        if (!finite_vec3(initial_joints[i])) return false;
        if (i == 0) continue;
        const float length = (initial_joints[i] - initial_joints[i - 1]).length();
        if (!std::isfinite(length) || length <= 1.0e-7F) return false;
        lengths.push_back(length);
        total_length += length;
    }

    result.joints = initial_joints;
    const Vec3 root = initial_joints.front();
    const float root_target_distance = (target - root).length();
    if (!std::isfinite(root_target_distance)) {
        result = {};
        return false;
    }

    if (root_target_distance >= total_length) {
        const Vec3 direction = (target - root).normalized();
        for (std::size_t i = 1; i < result.joints.size(); ++i) {
            result.joints[i] = result.joints[i - 1] + direction * lengths[i - 1];
        }
        result.iterations = 1;
    } else {
        for (std::size_t iteration = 0; iteration < settings.maximum_iterations; ++iteration) {
            result.joints.back() = target;
            for (std::size_t i = result.joints.size() - 1; i > 0; --i) {
                const Vec3 direction = (result.joints[i - 1] - result.joints[i]).normalized();
                result.joints[i - 1] = result.joints[i] + direction * lengths[i - 1];
            }
            result.joints.front() = root;
            for (std::size_t i = 1; i < result.joints.size(); ++i) {
                const Vec3 direction = (result.joints[i] - result.joints[i - 1]).normalized();
                result.joints[i] = result.joints[i - 1] + direction * lengths[i - 1];
            }
            result.iterations = iteration + 1;
            result.target_error = (result.joints.back() - target).length();
            if (result.target_error <= settings.tolerance) {
                result.converged = true;
                break;
            }
        }
    }

    result.target_error = (result.joints.back() - target).length();
    result.converged = result.target_error <= settings.tolerance;
    return true;
}

} // namespace mo2
