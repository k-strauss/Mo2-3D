#pragma once

#include "mo2/core/math.hpp"
#include "mo2/render/opengl_renderer.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace mo2 {

struct Quaternion {
    float x{0.0F}, y{0.0F}, z{0.0F}, w{1.0F};
    float length() const noexcept;
    Quaternion normalized() const noexcept;
    static Quaternion slerp(const Quaternion& a, const Quaternion& b, float t) noexcept;
};

struct Bone {
    std::string name;
    int parent_index{-1};
    Vec3 bind_translation{};
    Quaternion bind_rotation{};
    Vec3 bind_scale{1.0F, 1.0F, 1.0F};
    Mat4 inverse_bind_matrix{Mat4::identity()};
};

struct Skeleton {
    std::vector<Bone> bones;
    bool valid() const noexcept;
    int find_bone(const std::string& name) const noexcept;
};

struct VectorKey { double time{0.0}; Vec3 value{}; };
struct RotationKey { double time{0.0}; Quaternion value{}; };

struct BoneAnimationTrack {
    std::uint32_t bone_index{0};
    std::vector<VectorKey> translations;
    std::vector<RotationKey> rotations;
    std::vector<VectorKey> scales;
};

struct AnimationClip {
    std::string name;
    double duration_ticks{0.0};
    double ticks_per_second{25.0};
    bool looping{true};
    std::vector<BoneAnimationTrack> tracks;
    bool valid(std::size_t bone_count) const noexcept;
};

struct SkeletalPose {
    std::vector<Mat4> skin_matrices;
    bool valid() const noexcept { return !skin_matrices.empty(); }
};

class SkeletalAnimator {
public:
    bool set_model(Skeleton skeleton, std::vector<AnimationClip> clips);
    bool play(const std::string& clip_name, bool restart = false, float fade_seconds = 0.0F);
    void stop() noexcept;
    void update(float delta_seconds) noexcept;
    bool playing() const noexcept;
    double time_seconds() const noexcept;
    const std::string& current_clip() const noexcept;
    const SkeletalPose& pose() const noexcept;
    const Skeleton& skeleton() const noexcept;

private:
    struct LocalPose { Vec3 translation; Quaternion rotation; Vec3 scale; };
    const AnimationClip* find_clip(const std::string& name) const noexcept;
    void sample_clip(const AnimationClip& clip, double seconds, std::vector<LocalPose>& output) const;
    void rebuild_pose(const std::vector<LocalPose>& local_pose);

    Skeleton skeleton_;
    std::vector<AnimationClip> clips_;
    SkeletalPose pose_;
    std::string current_name_;
    std::string previous_name_;
    double time_seconds_{0.0};
    double previous_time_seconds_{0.0};
    float fade_duration_{0.0F};
    float fade_elapsed_{0.0F};
    bool playing_{false};
};

// CPU skinning produces ordinary vertices ready for the existing OpenGL upload path.
bool skin_mesh(const MeshData& source, const SkeletalPose& pose, MeshData& destination) noexcept;

} // namespace mo2
