#include "mo2/render/optimization.hpp"

#include <array>
#include <cassert>
#include <stdexcept>
#include <vector>

namespace {
mo2::RenderFrustum make_test_frustum() {
    mo2::RenderFrustum frustum;
    // Axis-aligned cube: -10 <= x,y,z <= 10.
    frustum.planes = {{
        {{{ 1.0F, 0.0F, 0.0F}}, 10.0F},
        {{{-1.0F, 0.0F, 0.0F}}, 10.0F},
        {{{ 0.0F, 1.0F, 0.0F}}, 10.0F},
        {{{ 0.0F,-1.0F, 0.0F}}, 10.0F},
        {{{ 0.0F, 0.0F, 1.0F}}, 10.0F},
        {{{ 0.0F, 0.0F,-1.0F}}, 10.0F}
    }};
    return frustum;
}
}

int main() {
    const auto frustum = make_test_frustum();
    assert(mo2::is_valid_render_frustum(frustum));

    mo2::RenderAabb inside;
    inside.center = {0.0F, 0.0F, 0.0F};
    inside.extents = {1.0F, 1.0F, 1.0F};
    assert(mo2::is_valid_render_aabb(inside));
    assert(mo2::is_visible(inside, frustum));

    mo2::RenderAabb outside = inside;
    outside.center = {12.0F, 0.0F, 0.0F};
    assert(!mo2::is_visible(outside, frustum));

    mo2::RenderAabb intersecting = inside;
    intersecting.center = {10.5F, 0.0F, 0.0F};
    assert(mo2::is_visible(intersecting, frustum));

    auto invalid_bounds = inside;
    invalid_bounds.extents[1] = -1.0F;
    assert(!mo2::is_valid_render_aabb(invalid_bounds));
    auto invalid_frustum = frustum;
    invalid_frustum.planes[0].normal = {0.0F, 0.0F, 0.0F};
    assert(!mo2::is_valid_render_frustum(invalid_frustum));

    std::vector<mo2::RenderInstance> instances(4);
    instances[0].mesh.value = 7;
    instances[0].material_key = 2;
    instances[0].world_bounds = inside;
    instances[1].mesh.value = 7;
    instances[1].material_key = 2;
    instances[1].world_bounds.center = {1.0F, 0.0F, 0.0F};
    instances[2].mesh.value = 7;
    instances[2].material_key = 3;
    instances[2].world_bounds = inside;
    instances[3].mesh.value = 8;
    instances[3].material_key = 2;
    instances[3].world_bounds = outside;

    mo2::RenderCullingStats stats;
    const auto batches = mo2::build_visible_instance_batches(instances, frustum, &stats);
    assert(stats.input_instances == 4);
    assert(stats.visible_instances == 3);
    assert(stats.culled_instances == 1);
    assert(batches.size() == 2);
    assert(batches[0].mesh.value == 7 && batches[0].material_key == 2);
    assert(batches[0].instances.size() == 2);
    assert(batches[1].mesh.value == 7 && batches[1].material_key == 3);
    assert(batches[1].instances.size() == 1);

    instances[0].mesh = {};
    const auto batches_with_invalid_handle =
        mo2::build_visible_instance_batches(instances, frustum, &stats);
    assert(stats.culled_instances == 2);
    assert(batches_with_invalid_handle.size() == 2);

    bool invalid_frustum_rejected = false;
    try {
        (void)mo2::build_visible_instance_batches(instances, invalid_frustum);
    } catch (const std::invalid_argument&) {
        invalid_frustum_rejected = true;
    }
    assert(invalid_frustum_rejected);
}
