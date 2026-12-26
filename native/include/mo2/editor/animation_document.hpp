#pragma once

#include "mo2/animation/skeletal_animation.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mo2::editor {

enum class AnimationKeyKind : std::uint8_t { Translation, Rotation, Scale };

class AnimationDocument {
public:
    bool set_model(Skeleton skeleton, std::vector<AnimationClip> clips);
    const Skeleton& skeleton() const noexcept;
    const std::vector<AnimationClip>& clips() const noexcept;
    const AnimationClip* selected_clip() const noexcept;
    const std::string& selected_clip_name() const noexcept;
    bool select_clip(const std::string& name) noexcept;
    bool add_clip(AnimationClip clip);
    bool rename_clip(const std::string& old_name, std::string new_name);
    bool set_clip_timing(const std::string& name, double duration_ticks,
                         double ticks_per_second);
    bool set_clip_looping(const std::string& name, bool looping);
    bool set_translation_key(const std::string& clip, std::uint32_t bone,
                             double time, const Vec3& value);
    bool set_rotation_key(const std::string& clip, std::uint32_t bone,
                          double time, const Quaternion& value);
    bool set_scale_key(const std::string& clip, std::uint32_t bone,
                       double time, const Vec3& value);
    bool remove_key(const std::string& clip, std::uint32_t bone,
                    std::size_t key_index, AnimationKeyKind kind);
    bool erase_clip(const std::string& name);
    bool modified() const noexcept;
    std::uint64_t revision() const noexcept;
    void mark_saved() noexcept;

private:
    enum class KeyKind : std::uint8_t { Translation, Rotation, Scale };
    AnimationClip* find_clip_mutable(const std::string& name) noexcept;
    bool set_vector_key(const std::string& clip, std::uint32_t bone,
                        double time, const Vec3& value, KeyKind kind);
    void touch() noexcept;

    Skeleton skeleton_;
    std::vector<AnimationClip> clips_;
    std::string selected_clip_;
    bool modified_{false};
    std::uint64_t revision_{0};
};

} // namespace mo2::editor
