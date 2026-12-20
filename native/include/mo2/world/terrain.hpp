#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mo2 {

struct TerrainVertex {
    std::array<float, 3> position{};
    std::array<float, 3> normal{0.0F, 1.0F, 0.0F};
    std::array<float, 2> uv{};
};

struct TerrainData {
    std::uint32_t width{0};
    std::uint32_t depth{0};
    float cell_size{1.0F};
    std::vector<float> heights;
};

struct TerrainMesh {
    std::vector<TerrainVertex> vertices;
    std::vector<std::uint32_t> indices;
};

bool is_valid_terrain(const TerrainData& terrain) noexcept;
bool sample_terrain_height(const TerrainData& terrain, float x, float z, float& height) noexcept;
TerrainMesh generate_terrain_mesh(const TerrainData& terrain);

struct VegetationSettings {
    float instances_per_square_meter{0.05F};
    float minimum_scale{0.8F};
    float maximum_scale{1.2F};
    float maximum_slope_degrees{35.0F};
    std::uint32_t seed{1337};
    std::uint32_t maximum_instances{100000};
};

struct VegetationInstance {
    std::array<float, 3> position{};
    float yaw_radians{0.0F};
    float scale{1.0F};
};

bool is_valid_vegetation_settings(const VegetationSettings& settings) noexcept;
std::vector<VegetationInstance> generate_vegetation(
    const TerrainData& terrain, const VegetationSettings& settings);

struct WaterSurfaceSettings {
    float level{0.0F};
    std::array<float, 3> color{0.05F, 0.25F, 0.35F};
    float opacity{0.75F};
    float wave_amplitude{0.15F};
    float wave_frequency{1.0F};
    float wave_speed{1.0F};
};

bool is_valid_water_settings(const WaterSurfaceSettings& settings) noexcept;

struct EnvironmentSettings {
    std::array<float, 3> sky_color{0.35F, 0.55F, 0.8F};
    std::array<float, 3> fog_color{0.65F, 0.7F, 0.75F};
    float fog_density{0.0F};
    float exposure{1.0F};
};

bool is_valid_environment_settings(const EnvironmentSettings& settings) noexcept;

} // namespace mo2
