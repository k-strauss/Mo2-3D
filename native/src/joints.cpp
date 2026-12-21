#include "mo2/physics/joints.hpp"

#include <algorithm>
#include <cmath>

namespace mo2 {
namespace {
bool finite(float v) noexcept { return std::isfinite(v); }
bool finite_vec(const Vec3& v) noexcept {
    return finite(v.x) && finite(v.y) && finite(v.z);
}
float length(const Vec3& v) noexcept {
    return std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
}
Vec3 normalized(const Vec3& v) noexcept {
    const float n = length(v);
    return n > 1.0e-7F ? Vec3{v.x/n, v.y/n, v.z/n} : Vec3{};
}
float distance(const Vec3& a, const Vec3& b) noexcept {
    return length(Vec3{b.x-a.x, b.y-a.y, b.z-a.z});
}
}

bool is_valid_joint_constraint(const JointConstraint& j, std::string* error) noexcept {
    auto fail = [error](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (error) error->clear();
    if (j.id == 0) return fail("joint id must be non-zero");
    if (j.body_a == 0 || j.body_b == 0 || j.body_a == j.body_b)
        return fail("joint must connect two distinct non-zero body ids");
    if (!finite_vec(j.local_anchor_a) || !finite_vec(j.local_anchor_b) || !finite_vec(j.axis))
        return fail("joint vectors must be finite");
    if (length(j.axis) <= 1.0e-7F) return fail("joint axis must be non-zero");
    if (!finite(j.minimum_distance) || !finite(j.maximum_distance) ||
        !finite(j.rest_length) || !finite(j.stiffness) || !finite(j.damping) ||
        !finite(j.break_force))
        return fail("joint parameters must be finite");
    if (j.minimum_distance < 0.0F || j.maximum_distance < j.minimum_distance ||
        j.rest_length < 0.0F || j.stiffness < 0.0F || j.stiffness > 1.0F ||
        j.damping < 0.0F || j.break_force < 0.0F)
        return fail("joint limits, stiffness, damping or break force are out of range");
    switch (j.type) {
        case JointType::Fixed: case JointType::Distance: case JointType::Hinge:
        case JointType::Slider: case JointType::Spring: break;
        default: return fail("unknown joint type");
    }
    return true;
}

JointSolveResult solve_joint_positions(const JointConstraint& j,
                                       Vec3& a, Vec3& b,
                                       float inv_a, float inv_b,
                                       float correction) noexcept {
    JointSolveResult result{};
    if (!is_valid_joint_constraint(j) || !finite_vec(a) || !finite_vec(b) ||
        !finite(inv_a) || !finite(inv_b) || inv_a < 0.0F || inv_b < 0.0F ||
        !finite(correction) || correction < 0.0F || correction > 1.0F)
        return result;
    const float total = inv_a + inv_b;
    if (total <= 0.0F) return result;

    const Vec3 delta{b.x-a.x, b.y-a.y, b.z-a.z};
    const float current = length(delta);
    if (!finite(current)) return result;

    float target = current;
    switch (j.type) {
        case JointType::Distance:
            target = std::clamp(current, j.minimum_distance, j.maximum_distance);
            break;
        case JointType::Spring:
            target = j.rest_length;
            correction *= j.stiffness;
            break;
        case JointType::Fixed:
        case JointType::Hinge:
        case JointType::Slider:
            target = 0.0F;
            break;
    }
    const float error = current - target;
    result.initial_error = std::fabs(error);
    const Vec3 direction = current > 1.0e-7F ? normalized(delta) : normalized(j.axis);
    const float amount = error * correction / total;
    a.x += direction.x * amount * inv_a;
    a.y += direction.y * amount * inv_a;
    a.z += direction.z * amount * inv_a;
    b.x -= direction.x * amount * inv_b;
    b.y -= direction.y * amount * inv_b;
    b.z -= direction.z * amount * inv_b;
    result.remaining_error = std::fabs(distance(a, b) - target);
    result.solved = finite(result.remaining_error);
    return result;
}

} // namespace mo2
