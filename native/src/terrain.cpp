#include "mo2/world/terrain.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace mo2 {
namespace {
bool finite(float value) noexcept { return std::isfinite(value); }

bool valid_color(const std::array<float, 3>& color) noexcept {
    return finite(color[0]) && finite(color[1]) && finite(color[2]) &&
           color[0] >= 0.0F && color[1] >= 0.0F && color[2] >= 0.0F;
}

bool sample_height_unchecked(const TerrainData& terrain, float x, float z, float& height) noexcept;

float height_at(const TerrainData& terrain, std::uint32_t x, std::uint32_t z) noexcept {
    return terrain.heights[static_cast<std::size_t>(z) * terrain.width + x];
}

std::array<float, 3> terrain_normal(const TerrainData& terrain, float x, float z) noexcept {
    const float max_x = static_cast<float>(terrain.width - 1U) * terrain.cell_size;
    const float max_z = static_cast<float>(terrain.depth - 1U) * terrain.cell_size;
    const float left_x = std::max(0.0F, x - terrain.cell_size);
    const float right_x = std::min(max_x, x + terrain.cell_size);
    const float back_z = std::max(0.0F, z - terrain.cell_size);
    const float front_z = std::min(max_z, z + terrain.cell_size);
    float left{}, right{}, back{}, front{};
    sample_height_unchecked(terrain, left_x, z, left);
    sample_height_unchecked(terrain, right_x, z, right);
    sample_height_unchecked(terrain, x, back_z, back);
    sample_height_unchecked(terrain, x, front_z, front);
    const float dx = std::max(right_x - left_x, 1.0e-6F);
    const float dz = std::max(front_z - back_z, 1.0e-6F);
    float nx = -(right - left) / dx;
    float ny = 1.0F;
    float nz = -(front - back) / dz;
    const float length = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (!finite(length) || length <= 1.0e-6F) return {0.0F, 1.0F, 0.0F};
    nx /= length; ny /= length; nz /= length;
    return {nx, ny, nz};
}

bool sample_height_unchecked(const TerrainData& terrain, float x, float z, float& height) noexcept {
    const float max_x = static_cast<float>(terrain.width - 1U) * terrain.cell_size;
    const float max_z = static_cast<float>(terrain.depth - 1U) * terrain.cell_size;
    if (!finite(x) || !finite(z) || x < 0.0F || z < 0.0F || x > max_x || z > max_z) return false;
    const float gx = x / terrain.cell_size;
    const float gz = z / terrain.cell_size;
    const auto x0 = static_cast<std::uint32_t>(std::floor(gx));
    const auto z0 = static_cast<std::uint32_t>(std::floor(gz));
    const auto x1 = std::min(x0 + 1U, terrain.width - 1U);
    const auto z1 = std::min(z0 + 1U, terrain.depth - 1U);
    const float tx = gx - static_cast<float>(x0);
    const float tz = gz - static_cast<float>(z0);
    const float top = height_at(terrain, x0, z0) * (1.0F - tx) + height_at(terrain, x1, z0) * tx;
    const float bottom = height_at(terrain, x0, z1) * (1.0F - tx) + height_at(terrain, x1, z1) * tx;
    height = top * (1.0F - tz) + bottom * tz;
    return finite(height);
}
}

bool is_valid_terrain(const TerrainData& terrain) noexcept {
    if (terrain.width < 2 || terrain.depth < 2 || terrain.width > 2048 ||
        terrain.depth > 2048 || !finite(terrain.cell_size) || terrain.cell_size <= 0.0F) {
        return false;
    }
    const auto expected = static_cast<std::size_t>(terrain.width) * terrain.depth;
    if (terrain.heights.size() != expected) return false;
    for (float height : terrain.heights) if (!finite(height)) return false;
    return true;
}

bool sample_terrain_height(const TerrainData& terrain, float x, float z, float& height) noexcept {
    return is_valid_terrain(terrain) && sample_height_unchecked(terrain, x, z, height);
}

TerrainMesh generate_terrain_mesh(const TerrainData& terrain) {
    if (!is_valid_terrain(terrain)) throw std::invalid_argument("Invalid terrain heightfield");
    const std::size_t vertex_count = static_cast<std::size_t>(terrain.width) * terrain.depth;
    const std::size_t quad_count = static_cast<std::size_t>(terrain.width - 1U) * (terrain.depth - 1U);
    if (vertex_count > std::numeric_limits<std::uint32_t>::max() || quad_count > std::numeric_limits<std::size_t>::max() / 6U)
        throw std::length_error("Terrain mesh is too large");
    TerrainMesh mesh;
    mesh.vertices.reserve(vertex_count);
    mesh.indices.reserve(quad_count * 6U);
    const float max_x = static_cast<float>(terrain.width - 1U) * terrain.cell_size;
    const float max_z = static_cast<float>(terrain.depth - 1U) * terrain.cell_size;
    for (std::uint32_t z = 0; z < terrain.depth; ++z) {
        for (std::uint32_t x = 0; x < terrain.width; ++x) {
            const float px = static_cast<float>(x) * terrain.cell_size;
            const float pz = static_cast<float>(z) * terrain.cell_size;
            mesh.vertices.push_back({{px, height_at(terrain, x, z), pz},
                                     terrain_normal(terrain, px, pz),
                                     {max_x > 0.0F ? px / max_x : 0.0F,
                                      max_z > 0.0F ? pz / max_z : 0.0F}});
        }
    }
    for (std::uint32_t z = 0; z + 1U < terrain.depth; ++z) {
        for (std::uint32_t x = 0; x + 1U < terrain.width; ++x) {
            const std::uint32_t a = z * terrain.width + x;
            const std::uint32_t b = a + 1U;
            const std::uint32_t c = a + terrain.width;
            const std::uint32_t d = c + 1U;
            mesh.indices.insert(mesh.indices.end(), {a, c, b, b, c, d});
        }
    }
    return mesh;
}

bool is_valid_vegetation_settings(const VegetationSettings& s) noexcept {
    return finite(s.instances_per_square_meter) && s.instances_per_square_meter >= 0.0F &&
           s.instances_per_square_meter <= 10.0F && finite(s.minimum_scale) &&
           finite(s.maximum_scale) && s.minimum_scale > 0.0F &&
           s.maximum_scale >= s.minimum_scale && s.maximum_scale <= 100.0F &&
           finite(s.maximum_slope_degrees) && s.maximum_slope_degrees >= 0.0F &&
           s.maximum_slope_degrees <= 90.0F && s.maximum_instances <= 1000000U;
}

std::vector<VegetationInstance> generate_vegetation(
    const TerrainData& terrain, const VegetationSettings& settings) {
    if (!is_valid_terrain(terrain) || !is_valid_vegetation_settings(settings))
        throw std::invalid_argument("Invalid terrain or vegetation settings");
    std::vector<VegetationInstance> result;
    if (settings.instances_per_square_meter == 0.0F || settings.maximum_instances == 0U) return result;
    const float area = static_cast<float>(terrain.width - 1U) * terrain.cell_size *
                       static_cast<float>(terrain.depth - 1U) * terrain.cell_size;
    const double requested = static_cast<double>(area) * settings.instances_per_square_meter;
    const auto count = static_cast<std::uint32_t>(std::min<double>(requested, settings.maximum_instances));
    result.reserve(count);
    std::mt19937 rng(settings.seed);
    std::uniform_real_distribution<float> x_dist(0.0F, static_cast<float>(terrain.width - 1U) * terrain.cell_size);
    std::uniform_real_distribution<float> z_dist(0.0F, static_cast<float>(terrain.depth - 1U) * terrain.cell_size);
    std::uniform_real_distribution<float> yaw_dist(0.0F, 6.28318530718F);
    std::uniform_real_distribution<float> scale_dist(settings.minimum_scale, settings.maximum_scale);
    const float min_normal_y = std::cos(settings.maximum_slope_degrees * 0.01745329252F);
    const std::uint64_t attempts = std::min<std::uint64_t>(
        static_cast<std::uint64_t>(count) * 8U + 32U, 8000000U);
    for (std::uint64_t i = 0; i < attempts && result.size() < count; ++i) {
        const float x = x_dist(rng);
        const float z = z_dist(rng);
        float y{};
        if (!sample_height_unchecked(terrain, x, z, y)) continue;
        const auto normal = terrain_normal(terrain, x, z);
        if (normal[1] < min_normal_y) continue;
        result.push_back({{x, y, z}, yaw_dist(rng), scale_dist(rng)});
    }
    return result;
}

bool is_valid_water_settings(const WaterSurfaceSettings& s) noexcept {
    return finite(s.level) && valid_color(s.color) && finite(s.opacity) &&
           s.opacity >= 0.0F && s.opacity <= 1.0F &&
           finite(s.wave_amplitude) && s.wave_amplitude >= 0.0F && s.wave_amplitude <= 100.0F &&
           finite(s.wave_frequency) && s.wave_frequency >= 0.0F && s.wave_frequency <= 1000.0F &&
           finite(s.wave_speed) && s.wave_speed >= 0.0F && s.wave_speed <= 1000.0F;
}

bool is_valid_environment_settings(const EnvironmentSettings& s) noexcept {
    return valid_color(s.sky_color) && valid_color(s.fog_color) &&
           finite(s.fog_density) && s.fog_density >= 0.0F && s.fog_density <= 10.0F &&
           finite(s.exposure) && s.exposure >= 0.0F && s.exposure <= 64.0F;
}

} // namespace mo2
