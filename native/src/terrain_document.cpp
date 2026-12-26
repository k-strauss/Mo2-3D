#include "mo2/editor/terrain_document.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace mo2::editor {
namespace {
bool finite(float value) noexcept { return std::isfinite(value); }

bool same(const TerrainBrush& a, const TerrainBrush& b) noexcept {
    return a.mode == b.mode && a.center_x == b.center_x && a.center_z == b.center_z &&
           a.radius == b.radius && a.strength == b.strength &&
           a.target_height == b.target_height;
}
}

TerrainDocument::TerrainDocument(TerrainData terrain) : terrain_(std::move(terrain)) {
    if (terrain_.width != 0U || terrain_.depth != 0U || !terrain_.heights.empty()) {
        if (!is_valid_terrain(terrain_)) throw std::invalid_argument("Invalid terrain document data");
    }
}

const TerrainData& TerrainDocument::terrain() const noexcept { return terrain_; }
const VegetationSettings& TerrainDocument::vegetation() const noexcept { return vegetation_; }
const WaterSurfaceSettings& TerrainDocument::water() const noexcept { return water_; }
const EnvironmentSettings& TerrainDocument::environment() const noexcept { return environment_; }
bool TerrainDocument::modified() const noexcept { return modified_; }
std::uint64_t TerrainDocument::revision() const noexcept { return revision_; }

void TerrainDocument::touch() noexcept {
    if (revision_ != std::numeric_limits<std::uint64_t>::max()) ++revision_;
    modified_ = true;
}

bool TerrainDocument::replace_terrain(TerrainData terrain) {
    if (!is_valid_terrain(terrain)) return false;
    if (terrain_.width == terrain.width && terrain_.depth == terrain.depth &&
        terrain_.cell_size == terrain.cell_size && terrain_.heights == terrain.heights) return true;
    terrain_ = std::move(terrain);
    touch();
    return true;
}

bool TerrainDocument::set_vegetation(const VegetationSettings& settings) noexcept {
    if (!is_valid_vegetation_settings(settings)) return false;
    if (vegetation_.instances_per_square_meter == settings.instances_per_square_meter &&
        vegetation_.minimum_scale == settings.minimum_scale &&
        vegetation_.maximum_scale == settings.maximum_scale &&
        vegetation_.maximum_slope_degrees == settings.maximum_slope_degrees &&
        vegetation_.seed == settings.seed &&
        vegetation_.maximum_instances == settings.maximum_instances) return true;
    vegetation_ = settings;
    touch();
    return true;
}

bool TerrainDocument::set_water(const WaterSurfaceSettings& settings) noexcept {
    if (!is_valid_water_settings(settings)) return false;
    if (water_.level == settings.level && water_.color == settings.color &&
        water_.opacity == settings.opacity && water_.wave_amplitude == settings.wave_amplitude &&
        water_.wave_frequency == settings.wave_frequency && water_.wave_speed == settings.wave_speed) return true;
    water_ = settings;
    touch();
    return true;
}

bool TerrainDocument::set_environment(const EnvironmentSettings& settings) noexcept {
    if (!is_valid_environment_settings(settings)) return false;
    if (environment_.sky_color == settings.sky_color && environment_.fog_color == settings.fog_color &&
        environment_.fog_density == settings.fog_density && environment_.exposure == settings.exposure) return true;
    environment_ = settings;
    touch();
    return true;
}

bool TerrainDocument::set_height(std::uint32_t x, std::uint32_t z, float height) noexcept {
    if (!is_valid_terrain(terrain_) || x >= terrain_.width || z >= terrain_.depth || !finite(height))
        return false;
    const auto index = static_cast<std::size_t>(z) * terrain_.width + x;
    if (terrain_.heights[index] != height) {
        terrain_.heights[index] = height;
        touch();
    }
    return true;
}

bool TerrainDocument::is_valid_brush(const TerrainData& terrain,
                                     const TerrainBrush& brush) noexcept {
    if (!is_valid_terrain(terrain) || !finite(brush.center_x) || !finite(brush.center_z) ||
        !finite(brush.radius) || brush.radius <= 0.0F || !finite(brush.strength) ||
        brush.strength < 0.0F || brush.strength > 100.0F || !finite(brush.target_height))
        return false;
    const float max_x = static_cast<float>(terrain.width - 1U) * terrain.cell_size;
    const float max_z = static_cast<float>(terrain.depth - 1U) * terrain.cell_size;
    if (brush.center_x < 0.0F || brush.center_z < 0.0F ||
        brush.center_x > max_x || brush.center_z > max_z) return false;
    switch (brush.mode) {
    case TerrainBrushMode::RaiseLower: return true;
    case TerrainBrushMode::Flatten:
    case TerrainBrushMode::Smooth: return brush.strength <= 1.0F;
    }
    return false;
}

bool TerrainDocument::apply_brush(const TerrainBrush& brush) {
    if (!is_valid_brush(terrain_, brush)) return false;
    if (brush.strength == 0.0F) return true;

    const std::vector<float> original = terrain_.heights;
    bool changed = false;
    const float radius_squared = brush.radius * brush.radius;
    for (std::uint32_t z = 0; z < terrain_.depth; ++z) {
        for (std::uint32_t x = 0; x < terrain_.width; ++x) {
            const float px = static_cast<float>(x) * terrain_.cell_size;
            const float pz = static_cast<float>(z) * terrain_.cell_size;
            const float dx = px - brush.center_x;
            const float dz = pz - brush.center_z;
            const float distance_squared = dx * dx + dz * dz;
            if (distance_squared > radius_squared) continue;
            const float distance = std::sqrt(distance_squared);
            const float falloff = 1.0F - distance / brush.radius;
            const auto index = static_cast<std::size_t>(z) * terrain_.width + x;
            const float before = original[index];
            float after = before;
            if (brush.mode == TerrainBrushMode::RaiseLower) {
                after += brush.strength * falloff;
            } else if (brush.mode == TerrainBrushMode::Flatten) {
                const float weight = brush.strength * falloff;
                after = before + (brush.target_height - before) * weight;
            } else {
                float sum = 0.0F;
                std::uint32_t count = 0;
                const std::uint32_t x0 = x == 0U ? 0U : x - 1U;
                const std::uint32_t z0 = z == 0U ? 0U : z - 1U;
                const std::uint32_t x1 = std::min(x + 1U, terrain_.width - 1U);
                const std::uint32_t z1 = std::min(z + 1U, terrain_.depth - 1U);
                for (std::uint32_t nz = z0; nz <= z1; ++nz) {
                    for (std::uint32_t nx = x0; nx <= x1; ++nx) {
                        sum += original[static_cast<std::size_t>(nz) * terrain_.width + nx];
                        ++count;
                    }
                }
                const float average = sum / static_cast<float>(count);
                const float weight = brush.strength * falloff;
                after = before + (average - before) * weight;
            }
            if (!finite(after)) return false;
            if (after != before) {
                terrain_.heights[index] = after;
                changed = true;
            }
        }
    }
    if (changed) touch();
    return true;
}

bool TerrainDocument::sample_height(float x, float z, float& height) const noexcept {
    return sample_terrain_height(terrain_, x, z, height);
}

TerrainMesh TerrainDocument::build_preview_mesh() const {
    return generate_terrain_mesh(terrain_);
}

void TerrainDocument::mark_saved() noexcept { modified_ = false; }

} // namespace mo2::editor
