#include "mo2/ai/nav_mesh.hpp"
#include <cassert>
#include <cmath>
#include <limits>
namespace { bool near(float a,float b,float e=0.001F){return std::fabs(a-b)<=e;} mo2::TerrainData flat(){mo2::TerrainData t;t.width=3;t.depth=3;t.cell_size=1;t.heights.assign(9,0);return t;} }
int main(){
 mo2::ai::NavMesh mesh;auto terrain=flat();assert(mesh.build(terrain));assert(!mesh.empty());assert(mesh.vertices().size()==9);assert(mesh.polygon_count()==8);
 for(const auto&p:mesh.polygons()){assert(near(p.normal.y,1));assert(!p.neighbors.empty());}
 mo2::Vec3 projected{};assert(mesh.project_point({0.5F,2,0.5F},projected,3));assert(near(projected.y,0));assert(!mesh.project_point({0.5F,2,0.5F},projected,1));
 auto path=mesh.find_path({0.1F,0,0.1F},{1.9F,0,1.9F});assert(path.size()>=2);assert(near(path.front().x,0.1F)&&near(path.front().z,0.1F));assert(near(path.back().x,1.9F)&&near(path.back().z,1.9F));
 assert(mesh.find_path({0,0,0},{1,0,1}).size()>=2);assert(mesh.find_path({0,10,0},{1,0,1},1).empty());
 mo2::ai::NavMeshSettings settings;settings.maximum_slope_degrees=5;settings.maximum_step_height=0.25F;auto steep=flat();steep.heights={0,0,0,0,10,0,0,0,0};assert(mesh.build(steep,settings));assert(mesh.polygon_count()<8);
 settings.maximum_slope_degrees=std::numeric_limits<float>::quiet_NaN();auto old=mesh.polygon_count();assert(!mesh.build(terrain,settings));assert(mesh.polygon_count()==old);
 assert(mesh.build(terrain));mesh.clear();assert(mesh.empty()&&mesh.polygon_count()==0);assert(!mesh.project_point({0,0,0},projected));assert(mesh.find_path({0,0,0},{1,0,1}).empty());return 0;
}
