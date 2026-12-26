#include "mo2/editor/terrain_document.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace mo2;
using namespace mo2::editor;

namespace {
TerrainData flat_terrain() {
    TerrainData terrain;
    terrain.width = 5;
    terrain.depth = 5;
    terrain.cell_size = 1.0F;
    terrain.heights.assign(25, 0.0F);
    return terrain;
}
}

int main() {
    TerrainDocument document(flat_terrain());
    assert(!document.modified());
    assert(document.revision() == 0);

    TerrainBrush raise;
    raise.mode = TerrainBrushMode::RaiseLower;
    raise.center_x = 2.0F;
    raise.center_z = 2.0F;
    raise.radius = 2.0F;
    raise.strength = 2.0F;
    assert(document.apply_brush(raise));
    assert(document.modified());
    assert(document.revision() == 1);
    float height = 0.0F;
    assert(document.sample_height(2.0F, 2.0F, height));
    assert(std::abs(height - 2.0F) < 1.0e-5F);
    assert(document.sample_height(0.0F, 0.0F, height));
    assert(std::abs(height) < 1.0e-5F);

    TerrainBrush flatten = raise;
    flatten.mode = TerrainBrushMode::Flatten;
    flatten.strength = 1.0F;
    flatten.target_height = 4.0F;
    assert(document.apply_brush(flatten));
    assert(document.sample_height(2.0F, 2.0F, height));
    assert(std::abs(height - 4.0F) < 1.0e-5F);

    TerrainBrush smooth = raise;
    smooth.mode = TerrainBrushMode::Smooth;
    smooth.strength = 0.5F;
    assert(document.apply_brush(smooth));

    const auto revision_before_invalid = document.revision();
    TerrainBrush invalid = raise;
    invalid.radius = -1.0F;
    assert(!document.apply_brush(invalid));
    assert(document.revision() == revision_before_invalid);

    VegetationSettings vegetation;
    vegetation.seed = 42;
    assert(document.set_vegetation(vegetation));
    WaterSurfaceSettings water;
    water.level = 3.0F;
    assert(document.set_water(water));
    EnvironmentSettings environment;
    environment.exposure = 1.5F;
    assert(document.set_environment(environment));
    assert(document.vegetation().seed == 42);
    assert(document.water().level == 3.0F);
    assert(document.environment().exposure == 1.5F);

    auto invalid_environment = environment;
    invalid_environment.exposure = -1.0F;
    assert(!document.set_environment(invalid_environment));

    const auto mesh = document.build_preview_mesh();
    assert(mesh.vertices.size() == 25);
    assert(mesh.indices.size() == 96);

    assert(document.set_height(0, 0, 7.0F));
    assert(!document.set_height(99, 0, 1.0F));
    assert(!document.set_height(0, 0, std::nanf("")));
    document.mark_saved();
    assert(!document.modified());

    TerrainDocument empty;
    assert(!empty.sample_height(0.0F, 0.0F, height));
    assert(!empty.set_height(0, 0, 1.0F));
    return 0;
}
