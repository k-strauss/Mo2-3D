#pragma once
#include "mo2/core/math.hpp"
#include "mo2/world/terrain.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
namespace mo2::ai {
struct NavMeshSettings { float maximum_slope_degrees{45.0F}; float maximum_step_height{1.0F}; };
struct NavPolygon { std::uint32_t vertices[3]{}; Vec3 center{}; Vec3 normal{0.0F,1.0F,0.0F}; std::vector<std::uint32_t> neighbors; };
class NavMesh {
public:
 bool build(const TerrainData& terrain,const NavMeshSettings& settings = {});
 void clear() noexcept;
 bool empty() const noexcept;
 std::size_t polygon_count() const noexcept;
 const std::vector<Vec3>& vertices() const noexcept;
 const std::vector<NavPolygon>& polygons() const noexcept;
 bool project_point(const Vec3& point,Vec3& projected,float max_distance=5.0F) const noexcept;
 std::vector<Vec3> find_path(const Vec3& start,const Vec3& goal,float projection_distance=5.0F) const;
private:
 std::vector<Vec3> vertices_;
 std::vector<NavPolygon> polygons_;
};
bool is_valid_nav_mesh_settings(const NavMeshSettings& settings) noexcept;
} // namespace mo2::ai
