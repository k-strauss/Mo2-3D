#include "mo2/animation/inverse_kinematics.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

namespace {
bool near(float a, float b, float epsilon = 0.002F) {
    return std::fabs(a - b) <= epsilon;
}
}

int main() {
    const std::vector<mo2::Vec3> chain{{0, 0, 0}, {1, 0, 0}, {2, 0, 0}};
    mo2::FabrikResult result;

    assert(mo2::solve_fabrik(chain, {1, 1, 0}, {}, result));
    assert(result.joints.size() == 3);
    assert(result.joints.front() == chain.front());
    assert(result.target_error <= 0.001F);
    assert(result.converged);
    assert(near((result.joints[1] - result.joints[0]).length(), 1.0F));
    assert(near((result.joints[2] - result.joints[1]).length(), 1.0F));

    assert(mo2::solve_fabrik(chain, {4, 0, 0}, {}, result));
    assert(!result.converged);
    assert(near(result.joints.back().x, 2.0F));
    assert(near(result.joints.back().y, 0.0F));

    assert(!mo2::solve_fabrik({{0, 0, 0}}, {1, 0, 0}, {}, result));
    assert(!mo2::solve_fabrik({{0, 0, 0}, {0, 0, 0}}, {1, 0, 0}, {}, result));
    assert(!mo2::solve_fabrik(chain, {1, 0, 0}, {0, 0.001F}, result));
    assert(!mo2::solve_fabrik(chain, {1, 0, 0}, {257, 0.001F}, result));
    assert(!mo2::solve_fabrik(chain, {1, 0, 0},
                              {32, std::numeric_limits<float>::quiet_NaN()}, result));
    assert(!mo2::solve_fabrik(chain,
                              {std::numeric_limits<float>::infinity(), 0, 0},
                              {}, result));
    return 0;
}
