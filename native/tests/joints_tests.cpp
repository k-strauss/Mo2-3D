#include "mo2/physics/joints.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <string>

namespace {
bool near(float a, float b, float e = 1.0e-4F) { return std::fabs(a-b) <= e; }
float distance(const mo2::Vec3& a, const mo2::Vec3& b) { const float x=b.x-a.x, y=b.y-a.y, z=b.z-a.z; return std::sqrt(x*x+y*y+z*z); }
}

int main() {
    using namespace mo2;
    JointConstraint joint;
    joint.id = 1;
    joint.body_a = 10;
    joint.body_b = 20;
    std::string error;
    assert(is_valid_joint_constraint(joint, &error) && error.empty());

    JointConstraint invalid = joint;
    invalid.body_b = invalid.body_a;
    assert(!is_valid_joint_constraint(invalid, &error) && !error.empty());
    invalid = joint;
    invalid.axis = {};
    assert(!is_valid_joint_constraint(invalid));
    invalid = joint;
    invalid.stiffness = 1.5F;
    assert(!is_valid_joint_constraint(invalid));
    invalid = joint;
    invalid.break_force = std::numeric_limits<float>::infinity();
    assert(!is_valid_joint_constraint(invalid));

    Vec3 a{0,0,0}, b{2,0,0};
    auto solved = solve_joint_positions(joint, a, b, 1, 1, 1);
    assert(solved.solved && near(distance(a,b),0.0F));

    joint.type = JointType::Distance;
    joint.minimum_distance = 1.0F;
    joint.maximum_distance = 3.0F;
    a = {0,0,0}; b = {2,0,0};
    solved = solve_joint_positions(joint, a, b, 1, 1);
    assert(solved.solved && near(distance(a,b),2.0F));
    b = {5,0,0};
    solved = solve_joint_positions(joint, a, b, 1, 1, 1);
    assert(solved.solved && near(distance(a,b),3.0F));

    joint.type = JointType::Spring;
    joint.rest_length = 1.0F;
    joint.stiffness = 0.5F;
    a = {0,0,0}; b = {3,0,0};
    solved = solve_joint_positions(joint, a, b, 1, 1, 1);
    assert(solved.solved && near(distance(a,b),2.0F));
    joint.stiffness = 1.0F;
    a = {0,0,0}; b = {3,0,0};
    solved = solve_joint_positions(joint, a, b, 1, 1, 1);
    assert(solved.solved && near(distance(a,b),1.0F));

    a = {0,0,0}; b = {2,0,0};
    solved = solve_joint_positions(joint, a, b, 0, 0);
    assert(!solved.solved);
    solved = solve_joint_positions(joint, a, b, 1, 1, 2);
    assert(!solved.solved);
    return 0;
}
