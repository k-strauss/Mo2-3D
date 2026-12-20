#include "mo2/physics/collision.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace mo2 {
namespace {
bool finite(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
float component(const Vec3& v, int axis) noexcept {
    return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
}
void set_component(Vec3& v, int axis, float x) noexcept {
    if (axis == 0) v.x = x;
    else if (axis == 1) v.y = x;
    else v.z = x;
}
int axes(CollisionDimension dimension) noexcept {
    return dimension == CollisionDimension::TwoD ? 2 : 3;
}
Vec3 flatten(Vec3 v, CollisionDimension dimension) noexcept {
    if (dimension == CollisionDimension::TwoD) v.z = 0.0F;
    return v;
}
float dot_dimension(const Vec3& a, const Vec3& b, CollisionDimension dimension) noexcept {
    return a.x*b.x + a.y*b.y + (dimension == CollisionDimension::ThreeD ? a.z*b.z : 0.0F);
}
}

bool is_valid_collision_aabb(const CollisionAabb& b) noexcept {
    return finite(b.minimum) && finite(b.maximum) &&
           b.minimum.x <= b.maximum.x && b.minimum.y <= b.maximum.y &&
           b.minimum.z <= b.maximum.z;
}
bool is_valid_collision_sphere(const CollisionSphere& s) noexcept {
    return finite(s.center) && std::isfinite(s.radius) && s.radius > 0.0F;
}
bool is_valid_collision_ray(const CollisionRay& r) noexcept {
    return finite(r.origin) && finite(r.direction) && r.direction.length() > 1.0e-7F;
}

bool overlap_aabb_aabb(const CollisionAabb& a, const CollisionAabb& b,
                       CollisionHit& hit, CollisionDimension dimension) noexcept {
    hit = {};
    if (!is_valid_collision_aabb(a) || !is_valid_collision_aabb(b)) return false;
    float min_depth = std::numeric_limits<float>::max();
    int axis = 0;
    for (int i=0; i<axes(dimension); ++i) {
        const float depth = std::min(component(a.maximum,i), component(b.maximum,i)) -
                            std::max(component(a.minimum,i), component(b.minimum,i));
        if (depth < 0.0F) return false;
        if (depth < min_depth) { min_depth=depth; axis=i; }
    }
    const float ca=(component(a.minimum,axis)+component(a.maximum,axis))*0.5F;
    const float cb=(component(b.minimum,axis)+component(b.maximum,axis))*0.5F;
    set_component(hit.normal,axis,cb>=ca?1.0F:-1.0F);
    hit.hit=true;
    hit.penetration=min_depth;
    hit.point=flatten((a.minimum+a.maximum)*0.5F,dimension);
    return true;
}

bool overlap_sphere_sphere(const CollisionSphere& a, const CollisionSphere& b,
                           CollisionHit& hit, CollisionDimension dimension) noexcept {
    hit={};
    if (!is_valid_collision_sphere(a) || !is_valid_collision_sphere(b)) return false;
    const Vec3 delta=flatten(b.center-a.center,dimension);
    const float distance_sq=dot_dimension(delta,delta,dimension);
    const float radii=a.radius+b.radius;
    if (distance_sq > radii*radii) return false;
    const float distance=std::sqrt(std::max(0.0F,distance_sq));
    hit.hit=true;
    hit.normal=distance>1.0e-7F?delta/distance:Vec3{1.0F,0.0F,0.0F};
    hit.penetration=radii-distance;
    hit.point=flatten(a.center+hit.normal*(a.radius-hit.penetration*0.5F),dimension);
    return true;
}

bool overlap_sphere_aabb(const CollisionSphere& s, const CollisionAabb& b,
                         CollisionHit& hit, CollisionDimension dimension) noexcept {
    hit={};
    if (!is_valid_collision_sphere(s) || !is_valid_collision_aabb(b)) return false;
    Vec3 closest{};
    for(int i=0;i<axes(dimension);++i)
        set_component(closest,i,std::clamp(component(s.center,i),component(b.minimum,i),component(b.maximum,i)));
    const Vec3 delta=flatten(s.center-closest,dimension);
    const float distance_sq=dot_dimension(delta,delta,dimension);
    if(distance_sq>s.radius*s.radius) return false;
    const float distance=std::sqrt(std::max(0.0F,distance_sq));
    hit.hit=true;
    hit.point=closest;
    if(distance>1.0e-7F) {
        hit.normal=delta/distance;
        hit.penetration=s.radius-distance;
    } else {
        float nearest=std::numeric_limits<float>::max();
        int axis=0; float sign=1.0F;
        for(int i=0;i<axes(dimension);++i) {
            const float low=component(s.center,i)-component(b.minimum,i);
            const float high=component(b.maximum,i)-component(s.center,i);
            if(low<nearest){nearest=low;axis=i;sign=-1.0F;}
            if(high<nearest){nearest=high;axis=i;sign=1.0F;}
        }
        set_component(hit.normal,axis,sign);
        hit.penetration=s.radius+nearest;
    }
    return true;
}

bool raycast_aabb(const CollisionRay& ray, const CollisionAabb& box,
                  CollisionHit& hit, CollisionDimension dimension) noexcept {
    hit={};
    if(!is_valid_collision_ray(ray)||!is_valid_collision_aabb(box)) return false;
    float t_min=0.0F;
    float t_max=std::numeric_limits<float>::max();
    int hit_axis=-1; float hit_sign=0.0F;
    for(int i=0;i<axes(dimension);++i) {
        const float origin=component(ray.origin,i), direction=component(ray.direction,i);
        const float low=component(box.minimum,i), high=component(box.maximum,i);
        if(std::fabs(direction)<1.0e-8F) {
            if(origin<low||origin>high) return false;
            continue;
        }
        float t1=(low-origin)/direction, t2=(high-origin)/direction;
        float sign=-1.0F;
        if(t1>t2){std::swap(t1,t2);sign=1.0F;}
        if(t1>t_min){t_min=t1;hit_axis=i;hit_sign=sign;}
        t_max=std::min(t_max,t2);
        if(t_min>t_max) return false;
    }
    if(t_max<0.0F) return false;
    const float t=t_min;
    hit.hit=true; hit.distance=t; hit.point=flatten(ray.origin+ray.direction*t,dimension);
    if(hit_axis>=0)set_component(hit.normal,hit_axis,hit_sign);
    else hit.normal=flatten(ray.direction*-1.0F,dimension).normalized();
    return true;
}

bool raycast_sphere(const CollisionRay& ray, const CollisionSphere& sphere,
                    CollisionHit& hit, CollisionDimension dimension) noexcept {
    hit={};
    if(!is_valid_collision_ray(ray)||!is_valid_collision_sphere(sphere)) return false;
    const Vec3 offset=flatten(ray.origin-sphere.center,dimension);
    const Vec3 direction=flatten(ray.direction,dimension);
    const float a=dot_dimension(direction,direction,dimension);
    const float b=2.0F*dot_dimension(offset,direction,dimension);
    const float c=dot_dimension(offset,offset,dimension)-sphere.radius*sphere.radius;
    const float discriminant=b*b-4.0F*a*c;
    if(discriminant<0.0F) return false;
    const float root=std::sqrt(discriminant);
    float t=(-b-root)/(2.0F*a);
    if(t<0.0F)t=(-b+root)/(2.0F*a);
    if(t<0.0F)return false;
    hit.hit=true; hit.distance=t;
    hit.point=flatten(ray.origin+ray.direction*t,dimension);
    hit.normal=flatten(hit.point-sphere.center,dimension).normalized();
    return true;
}

} // namespace mo2
