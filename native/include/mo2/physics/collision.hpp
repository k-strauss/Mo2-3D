#pragma once

#include "mo2/core/math.hpp"

namespace mo2 {

enum class CollisionDimension { TwoD, ThreeD };

struct CollisionAabb {
    Vec3 minimum{};
    Vec3 maximum{};
};

struct CollisionSphere {
    Vec3 center{};
    float radius{0.5F};
};

struct CollisionRay {
    Vec3 origin{};
    Vec3 direction{0.0F, 0.0F, -1.0F};
};

struct CollisionHit {
    bool hit{false};
    float distance{0.0F}; // Ray parameter t; direction need not be normalized.
    Vec3 point{};
    Vec3 normal{};
    float penetration{0.0F};
};

bool is_valid_collision_aabb(const CollisionAabb& box) noexcept;
bool is_valid_collision_sphere(const CollisionSphere& sphere) noexcept;
bool is_valid_collision_ray(const CollisionRay& ray) noexcept;

bool overlap_aabb_aabb(const CollisionAabb& a, const CollisionAabb& b,
                       CollisionHit& hit,
                       CollisionDimension dimension = CollisionDimension::ThreeD) noexcept;
bool overlap_sphere_sphere(const CollisionSphere& a, const CollisionSphere& b,
                           CollisionHit& hit,
                           CollisionDimension dimension = CollisionDimension::ThreeD) noexcept;
bool overlap_sphere_aabb(const CollisionSphere& sphere, const CollisionAabb& box,
                         CollisionHit& hit,
                         CollisionDimension dimension = CollisionDimension::ThreeD) noexcept;

bool raycast_aabb(const CollisionRay& ray, const CollisionAabb& box,
                  CollisionHit& hit,
                  CollisionDimension dimension = CollisionDimension::ThreeD) noexcept;
bool raycast_sphere(const CollisionRay& ray, const CollisionSphere& sphere,
                    CollisionHit& hit,
                    CollisionDimension dimension = CollisionDimension::ThreeD) noexcept;

} // namespace mo2
