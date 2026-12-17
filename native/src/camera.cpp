#include "mo2/core/camera.hpp"

#include <cmath>

namespace mo2 {

bool Camera::set_viewport(int width, int height) noexcept {
    if (width <= 0 || height <= 0) return false;
    aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    return true;
}

Vec3 Camera::forward() const noexcept {
    const float pitch=radians(transform.rotation.x);
    const float yaw=radians(transform.rotation.y);
    return Vec3{-std::sin(yaw)*std::cos(pitch), std::sin(pitch),
                -std::cos(yaw)*std::cos(pitch)}.normalized();
}

Vec3 Camera::right() const noexcept {
    const Vec3 f=forward();
    Vec3 r=Vec3::cross(f, {0.0F,1.0F,0.0F}).normalized();
    if (r.length()==0) r={1.0F,0.0F,0.0F};
    return r;
}

Vec3 Camera::up() const noexcept {
    Vec3 u=Vec3::cross(right(),forward()).normalized();
    const float roll=radians(transform.rotation.z);
    const Vec3 r=right();
    return (u*std::cos(roll)+r*std::sin(roll)).normalized();
}

Mat4 Camera::view_matrix() const noexcept {
    return Mat4::look_at(transform.position, transform.position+forward(), up());
}

Mat4 Camera::projection_matrix() const noexcept {
    if (aspect_ratio<=0 || near_plane<=0 || far_plane<=near_plane) return {};
    if (projection==ProjectionType::Orthographic) {
        if (orthographic_height<=0) return {};
        const float half_h=orthographic_height*0.5F;
        const float half_w=half_h*aspect_ratio;
        return Mat4::orthographic(-half_w,half_w,-half_h,half_h,near_plane,far_plane);
    }
    return Mat4::perspective(vertical_fov_degrees,aspect_ratio,near_plane,far_plane);
}

Mat4 Camera::view_projection_matrix() const noexcept {
    return projection_matrix()*view_matrix();
}

bool Camera::screen_point_to_ray(float pixel_x, float pixel_y, int width, int height,
                                 Ray& result) const noexcept {
    if (width<=0 || height<=0 || pixel_x<0 || pixel_y<0 ||
        pixel_x>static_cast<float>(width) || pixel_y>static_cast<float>(height) ||
        aspect_ratio<=0 || near_plane<=0 || far_plane<=near_plane) return false;
    if (projection==ProjectionType::Orthographic && orthographic_height<=0) return false;
    if (projection==ProjectionType::Perspective &&
        (vertical_fov_degrees<=0 || vertical_fov_degrees>=180)) return false;
    const float nx=2.0F*pixel_x/static_cast<float>(width)-1.0F;
    const float ny=1.0F-2.0F*pixel_y/static_cast<float>(height);
    const Vec3 f=forward(), r=right(), u=up();
    if (projection==ProjectionType::Orthographic) {
        const float half_h=orthographic_height*0.5F;
        result.origin=transform.position+r*(nx*half_h*aspect_ratio)+u*(ny*half_h);
        result.direction=f;
    } else {
        if (vertical_fov_degrees<=0 || vertical_fov_degrees>=180) return false;
        const float half_h=std::tan(radians(vertical_fov_degrees)*0.5F);
        result.origin=transform.position;
        result.direction=(f+r*(nx*half_h*aspect_ratio)+u*(ny*half_h)).normalized();
    }
    return result.direction.length()>0;
}

} // namespace mo2
