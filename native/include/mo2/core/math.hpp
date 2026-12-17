#pragma once

#include <cmath>

namespace mo2 {

constexpr float radians(float degrees) noexcept {
    return degrees * 0.017453292519943295769F;
}

struct Vec3 {
    float x{0.0F};
    float y{0.0F};
    float z{0.0F};

    constexpr Vec3 operator+(const Vec3& other) const noexcept { return {x + other.x, y + other.y, z + other.z}; }
    constexpr Vec3 operator-(const Vec3& other) const noexcept { return {x - other.x, y - other.y, z - other.z}; }
    constexpr Vec3 operator*(float scalar) const noexcept { return {x * scalar, y * scalar, z * scalar}; }
    constexpr Vec3 operator/(float scalar) const noexcept { return scalar == 0.0F ? Vec3{} : Vec3{x / scalar, y / scalar, z / scalar}; }
    constexpr bool operator==(const Vec3& other) const noexcept { return x == other.x && y == other.y && z == other.z; }
    float length() const noexcept { return std::sqrt(x * x + y * y + z * z); }
    Vec3 normalized() const noexcept { const float n = length(); return n > 1.0e-7F ? *this / n : Vec3{}; }
    static constexpr float dot(const Vec3& a, const Vec3& b) noexcept { return a.x*b.x + a.y*b.y + a.z*b.z; }
    static constexpr Vec3 cross(const Vec3& a, const Vec3& b) noexcept {
        return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    }
};

struct Mat4 {
    // OpenGL-compatible column-major storage: element(row, column) = values[column * 4 + row].
    float values[16]{};

    constexpr float& at(int row, int column) noexcept { return values[column * 4 + row]; }
    constexpr float at(int row, int column) const noexcept { return values[column * 4 + row]; }

    static constexpr Mat4 identity() noexcept {
        Mat4 m{}; m.at(0,0)=1; m.at(1,1)=1; m.at(2,2)=1; m.at(3,3)=1; return m;
    }
    static constexpr Mat4 translation(const Vec3& p) noexcept {
        Mat4 m=identity(); m.at(0,3)=p.x; m.at(1,3)=p.y; m.at(2,3)=p.z; return m;
    }
    static constexpr Mat4 scaling(const Vec3& s) noexcept {
        Mat4 m=identity(); m.at(0,0)=s.x; m.at(1,1)=s.y; m.at(2,2)=s.z; return m;
    }
    static Mat4 rotation_x(float degrees) noexcept {
        Mat4 m=identity(); const float c=std::cos(radians(degrees)), s=std::sin(radians(degrees));
        m.at(1,1)=c; m.at(2,1)=s; m.at(1,2)=-s; m.at(2,2)=c; return m;
    }
    static Mat4 rotation_y(float degrees) noexcept {
        Mat4 m=identity(); const float c=std::cos(radians(degrees)), s=std::sin(radians(degrees));
        m.at(0,0)=c; m.at(2,0)=-s; m.at(0,2)=s; m.at(2,2)=c; return m;
    }
    static Mat4 rotation_z(float degrees) noexcept {
        Mat4 m=identity(); const float c=std::cos(radians(degrees)), s=std::sin(radians(degrees));
        m.at(0,0)=c; m.at(1,0)=s; m.at(0,1)=-s; m.at(1,1)=c; return m;
    }
    static Mat4 perspective(float vertical_fov_degrees, float aspect, float near_plane, float far_plane) noexcept {
        Mat4 m{};
        if (aspect <= 0 || near_plane <= 0 || far_plane <= near_plane ||
            vertical_fov_degrees <= 0 || vertical_fov_degrees >= 180) return m;
        const float f=1.0F/std::tan(radians(vertical_fov_degrees)*0.5F);
        m.at(0,0)=f/aspect; m.at(1,1)=f;
        m.at(2,2)=(far_plane+near_plane)/(near_plane-far_plane);
        m.at(2,3)=(2.0F*far_plane*near_plane)/(near_plane-far_plane);
        m.at(3,2)=-1.0F; return m;
    }
    static Mat4 orthographic(float left, float right, float bottom, float top, float near_plane, float far_plane) noexcept {
        Mat4 m=identity();
        if (right==left || top==bottom || far_plane==near_plane) return Mat4{};
        m.at(0,0)=2.0F/(right-left); m.at(1,1)=2.0F/(top-bottom); m.at(2,2)=-2.0F/(far_plane-near_plane);
        m.at(0,3)=-(right+left)/(right-left); m.at(1,3)=-(top+bottom)/(top-bottom);
        m.at(2,3)=-(far_plane+near_plane)/(far_plane-near_plane); return m;
    }
    static Mat4 look_at(const Vec3& eye, const Vec3& target, const Vec3& up) noexcept {
        const Vec3 f=(target-eye).normalized();
        const Vec3 s=Vec3::cross(f,up).normalized();
        const Vec3 u=Vec3::cross(s,f);
        if (f.length()==0 || s.length()==0) return identity();
        Mat4 m=identity();
        m.at(0,0)=s.x; m.at(0,1)=s.y; m.at(0,2)=s.z; m.at(0,3)=-Vec3::dot(s,eye);
        m.at(1,0)=u.x; m.at(1,1)=u.y; m.at(1,2)=u.z; m.at(1,3)=-Vec3::dot(u,eye);
        m.at(2,0)=-f.x; m.at(2,1)=-f.y; m.at(2,2)=-f.z; m.at(2,3)=Vec3::dot(f,eye);
        return m;
    }
    constexpr Mat4 operator*(const Mat4& b) const noexcept {
        Mat4 out{};
        for(int c=0;c<4;++c) for(int r=0;r<4;++r)
            for(int k=0;k<4;++k) out.at(r,c)+=at(r,k)*b.at(k,c);
        return out;
    }
};

struct Transform {
    Vec3 position{};
    Vec3 rotation{}; // Euler angles in degrees: X, Y, Z.
    Vec3 scale{1.0F, 1.0F, 1.0F};

    Mat4 matrix() const noexcept {
        return Mat4::translation(position) * Mat4::rotation_z(rotation.z) *
               Mat4::rotation_y(rotation.y) * Mat4::rotation_x(rotation.x) *
               Mat4::scaling(scale);
    }
};

} // namespace mo2
