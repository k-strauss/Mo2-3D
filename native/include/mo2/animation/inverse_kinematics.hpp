#pragma once

#include "mo2/core/math.hpp"

#include <cstddef>
#include <vector>

namespace mo2 {

struct FabrikSettings {
    std::size_t maximum_iterations{32};
    float tolerance{0.001F};
};

struct FabrikResult {
    std::vector<Vec3> joints;
    std::size_t iterations{0};
    float target_error{0.0F};
    bool converged{false};
};

bool solve_fabrik(const std::vector<Vec3>& initial_joints,
                  const Vec3& target,
                  const FabrikSettings& settings,
                  FabrikResult& result);

} // namespace mo2
