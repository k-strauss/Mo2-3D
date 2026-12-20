#include "mo2/physics/collision.hpp"

#include <cassert>
#include <cmath>

namespace {
bool near(float a,float b,float e=1.0e-4F){return std::fabs(a-b)<=e;}
}
int main(){
    using namespace mo2;
    CollisionHit hit{};
    const CollisionAabb a{{-1,-1,-1},{1,1,1}};
    const CollisionAabb b{{0,0,0},{2,2,2}};
    assert(is_valid_collision_aabb(a));
    assert(overlap_aabb_aabb(a,b,hit));
    assert(hit.hit&&near(hit.penetration,1.0F));
    const CollisionAabb separated{{3,3,3},{4,4,4}};
    assert(!overlap_aabb_aabb(a,separated,hit));
    const CollisionSphere s1{{0,0,0},1};
    const CollisionSphere s2{{1.5F,0,0},1};
    assert(is_valid_collision_sphere(s1));
    assert(overlap_sphere_sphere(s1,s2,hit));
    assert(near(hit.penetration,0.5F)&&near(hit.normal.x,1.0F));
    assert(!overlap_sphere_sphere(s1,{{3,0,0},1},hit));
    assert(overlap_sphere_aabb({{1.5F,0,0},0.75F},a,hit));
    assert(near(hit.penetration,0.25F));
    assert(overlap_sphere_aabb({{0,0,0},0.5F},a,hit));
    assert(hit.penetration>0.5F);
    assert(overlap_sphere_aabb({{0,0,0},0.5F},a,hit,CollisionDimension::TwoD));
    assert(!overlap_sphere_aabb({{0,0,5},0.5F},a,hit,CollisionDimension::ThreeD));
    const CollisionRay ray{{-3,0,0},{1,0,0}};
    assert(is_valid_collision_ray(ray));
    assert(raycast_aabb(ray,a,hit));
    assert(near(hit.distance,2.0F)&&near(hit.point.x,-1.0F)&&near(hit.normal.x,-1.0F));
    assert(raycast_sphere(ray,s1,hit));
    assert(near(hit.distance,2.0F)&&near(hit.point.x,-1.0F));
    assert(!raycast_aabb({{-3,3,0},{1,0,0}},a,hit));
    assert(!raycast_sphere({{0,0,0},{0,0,0}},s1,hit));
    assert(!is_valid_collision_sphere({{0,0,0},-1}));
    assert(!is_valid_collision_aabb({{1,0,0},{0,1,1}}));
    return 0;
}
