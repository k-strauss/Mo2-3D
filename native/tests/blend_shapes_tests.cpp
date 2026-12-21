#include "mo2/animation/blend_shapes.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

namespace {
bool near(float a, float b, float epsilon = 0.001F) {
    return std::fabs(a - b) <= epsilon;
}

mo2::MeshData make_triangle() {
    mo2::MeshData mesh;
    mesh.vertices.resize(3);
    mesh.indices = {0, 1, 2};
    for (auto& vertex : mesh.vertices) vertex.normal[2] = 1.0F;
    return mesh;
}
}

int main() {
    auto base = make_triangle();
    mo2::BlendShapeTarget smile;
    smile.name = "smile";
    smile.deltas.resize(3);
    smile.deltas[0].position = {0.0F, 1.0F, 0.0F};
    smile.deltas[1].position = {0.0F, 0.5F, 0.0F};
    smile.deltas[0].normal = {0.0F, 0.0F, -0.25F};

    mo2::BlendShapeTarget blink;
    blink.name = "blink";
    blink.minimum_weight = 0.0F;
    blink.maximum_weight = 1.0F;
    blink.deltas.resize(3);
    blink.deltas[2].position = {0.0F, -0.25F, 0.0F};

    assert(mo2::is_valid_blend_shape_target(smile, 3));
    assert(!mo2::is_valid_blend_shape_target(smile, 2));

    mo2::MeshData output;
    assert(mo2::apply_blend_shapes(base, {smile, blink}, {1.0F, 0.5F}, output));
    assert(near(output.vertices[0].position[1], 1.0F));
    assert(near(output.vertices[1].position[1], 0.5F));
    assert(near(output.vertices[2].position[1], -0.125F));
    assert(near(output.vertices[0].normal[2], 1.0F));
    assert(near(base.vertices[0].position[1], 0.0F));

    assert(!mo2::apply_blend_shapes(base, {smile}, {}, output));
    assert(!mo2::apply_blend_shapes(base, {smile}, {1.1F}, output));
    assert(!mo2::apply_blend_shapes(base, {smile}, {
        std::numeric_limits<float>::quiet_NaN()}, output));
    auto duplicate = blink;
    duplicate.name = smile.name;
    assert(!mo2::apply_blend_shapes(base, {smile, duplicate}, {0.0F, 0.0F}, output));

    mo2::BlendShapeController controller;
    assert(controller.set_targets({smile, blink}, 3));
    assert(controller.target_count() == 2);
    assert(controller.vertex_count() == 3);
    assert(controller.set_weight("smile", 0.75F));
    assert(controller.set_weight("blink", 0.25F));
    assert(!controller.set_weight("unknown", 0.5F));
    assert(!controller.set_weight("smile", 2.0F));
    float weight = 0.0F;
    assert(controller.get_weight("smile", weight) && near(weight, 0.75F));
    assert(controller.apply(base, output));
    assert(near(output.vertices[0].position[1], 0.75F));
    controller.reset_weights();
    assert(controller.get_weight("smile", weight) && near(weight, 0.0F));
    assert(!controller.apply(make_triangle(), output) == false); // matching vertex count remains valid

    auto bad = smile;
    bad.deltas[0].position.x = std::numeric_limits<float>::infinity();
    assert(!controller.set_targets({bad}, 3));
    assert(controller.target_count() == 2); // failed replacement preserves prior configuration

    return 0;
}
