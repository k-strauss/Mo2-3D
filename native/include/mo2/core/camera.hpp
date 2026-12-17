#pragma once

#include "mo2/core/math.hpp"

namespace mo2 {

enum class ProjectionType { Perspective, Orthographic };

struct Ray {
    Vec3 origin{};
    Vec3 direction{0.0F, 0.0F, -1.0F};
};

class Camera {
public:
    Transform transform{};
    ProjectionType projection{ProjectionType::Perspective};
    float vertical_fov_degrees{60.0F};
    float orthographic_height{10.0F};
    float near_plane{0.1F};
    float far_plane{1000.0F};
    float aspect_ratio{16.0F / 9.0F};

    bool set_viewport(int width, int height) noexcept;
    Vec3 forward() const noexcept;
    Vec3 right() const noexcept;
    Vec3 up() const noexcept;
    Mat4 view_matrix() const noexcept;
    Mat4 projection_matrix() const noexcept;
    Mat4 view_projection_matrix() const noexcept;
    bool screen_point_to_ray(float pixel_x, float pixel_y, int viewport_width,
                             int viewport_height, Ray& result) const noexcept;
};

} // namespace mo2
