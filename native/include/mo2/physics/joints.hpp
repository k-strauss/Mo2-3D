#pragma once

#include "mo2/core/math.hpp"

#include <cstdint>
#include <string>

namespace mo2 {

enum class JointType { Fixed, Distance, Hinge, Slider, Spring };

struct JointConstraint {
    std::uint64_t id{0};
    JointType type{JointType::Fixed};
    std::uint64_t body_a{0};
    std::uint64_t body_b{0};
    Vec3 local_anchor_a{};
    Vec3 local_anchor_b{};
    Vec3 axis{1.0F, 0.0F, 0.0F};
    float minimum_distance{0.0F};
    float maximum_distance{0.0F};
    float rest_length{0.0F};
    float stiffness{0.5F};
    float damping{0.0F};
    float break_force{0.0F}; // 0 disables break-force monitoring.
    bool collide_connected{false};
};

struct JointSolveResult {
    bool solved{false};
    float initial_error{0.0F};
    float remaining_error{0.0F};
};

bool is_valid_joint_constraint(const JointConstraint& joint,
                               std::string* error = nullptr) noexcept;

// Applies a bounded positional correction to two world-space anchor positions.
// inverse_mass=0 represents a static body. Rotational constraints are described
// by JointConstraint but are not solved by this translational helper.
JointSolveResult solve_joint_positions(const JointConstraint& joint,
                                       Vec3& anchor_a, Vec3& anchor_b,
                                       float inverse_mass_a, float inverse_mass_b,
                                       float correction = 0.8F) noexcept;

} // namespace mo2
