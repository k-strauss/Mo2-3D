#pragma once

#include "mo2/world/terrain.hpp"

#include <cstdint>
#include <string>

namespace mo2::editor {

enum class TerrainBrushMode : std::uint8_t { RaiseLower, Flatten, Smooth };

struct TerrainBrush {
    TerrainBrushMode mode{TerrainBrushMode::RaiseLower};
    float center_x{0.0F};
    float center_z{0.0F};
    float radius{2.0F};
    float strength{1.0F};
    float target_height{0.0F};
};

class TerrainDocument {
public:
    explicit TerrainDocument(TerrainData terrain = {});

    const TerrainData& terrain() const noexcept;
    const VegetationSettings& vegetation() const noexcept;
    const WaterSurfaceSettings& water() const noexcept;
    const EnvironmentSettings& environment() const noexcept;
    bool modified() const noexcept;
    std::uint64_t revision() const noexcept;

    bool replace_terrain(TerrainData terrain);
    bool set_vegetation(const VegetationSettings& settings) noexcept;
    bool set_water(const WaterSurfaceSettings& settings) noexcept;
    bool set_environment(const EnvironmentSettings& settings) noexcept;
    bool set_height(std::uint32_t x, std::uint32_t z, float height) noexcept;
    bool apply_brush(const TerrainBrush& brush);
    bool sample_height(float x, float z, float& height) const noexcept;
    TerrainMesh build_preview_mesh() const;
    void mark_saved() noexcept;

    static bool is_valid_brush(const TerrainData& terrain,
                               const TerrainBrush& brush) noexcept;

private:
    void touch() noexcept;

    TerrainData terrain_;
    VegetationSettings vegetation_{};
    WaterSurfaceSettings water_{};
    EnvironmentSettings environment_{};
    bool modified_{false};
    std::uint64_t revision_{0};
};

} // namespace mo2::editor
