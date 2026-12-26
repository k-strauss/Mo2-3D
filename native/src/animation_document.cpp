#include "mo2/editor/animation_document.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <iterator>
#include <utility>

namespace mo2::editor {
namespace {
bool finite_vec3(const Vec3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
}

bool AnimationDocument::set_model(Skeleton skeleton, std::vector<AnimationClip> clips) {
    if (!skeleton.valid()) return false;
    for (std::size_t i = 0; i < clips.size(); ++i) {
        if (!clips[i].valid(skeleton.bones.size())) return false;
        for (std::size_t j = i + 1; j < clips.size(); ++j)
            if (clips[i].name == clips[j].name) return false;
    }
    skeleton_ = std::move(skeleton);
    clips_ = std::move(clips);
    selected_clip_ = clips_.empty() ? std::string{} : clips_.front().name;
    modified_ = false;
    revision_ = 0;
    return true;
}

const Skeleton& AnimationDocument::skeleton() const noexcept { return skeleton_; }
const std::vector<AnimationClip>& AnimationDocument::clips() const noexcept { return clips_; }
const std::string& AnimationDocument::selected_clip_name() const noexcept { return selected_clip_; }

const AnimationClip* AnimationDocument::selected_clip() const noexcept {
    for (const auto& clip : clips_) if (clip.name == selected_clip_) return &clip;
    return nullptr;
}

AnimationClip* AnimationDocument::find_clip_mutable(const std::string& name) noexcept {
    for (auto& clip : clips_) if (clip.name == name) return &clip;
    return nullptr;
}

bool AnimationDocument::select_clip(const std::string& name) noexcept {
    if (!find_clip_mutable(name)) return false;
    selected_clip_ = name;
    return true;
}

bool AnimationDocument::add_clip(AnimationClip clip) {
    if (!skeleton_.valid() || !clip.valid(skeleton_.bones.size()) ||
        find_clip_mutable(clip.name)) return false;
    clips_.push_back(std::move(clip));
    if (selected_clip_.empty()) selected_clip_ = clips_.back().name;
    touch();
    return true;
}

bool AnimationDocument::rename_clip(const std::string& old_name, std::string new_name) {
    if (new_name.empty() || find_clip_mutable(new_name)) return false;
    auto* clip = find_clip_mutable(old_name);
    if (!clip) return false;
    clip->name = std::move(new_name);
    if (selected_clip_ == old_name) selected_clip_ = clip->name;
    touch();
    return true;
}

bool AnimationDocument::set_clip_timing(const std::string& name, double duration,
                                        double ticks_per_second) {
    auto* clip = find_clip_mutable(name);
    if (!clip) return false;
    AnimationClip candidate = *clip;
    candidate.duration_ticks = duration;
    candidate.ticks_per_second = ticks_per_second;
    if (!candidate.valid(skeleton_.bones.size())) return false;
    *clip = std::move(candidate);
    touch();
    return true;
}

bool AnimationDocument::set_clip_looping(const std::string& name, bool looping) {
    auto* clip = find_clip_mutable(name);
    if (!clip) return false;
    if (clip->looping != looping) {
        clip->looping = looping;
        touch();
    }
    return true;
}

bool AnimationDocument::set_vector_key(const std::string& name, std::uint32_t bone,
                                       double time, const Vec3& value, KeyKind kind) {
    if (bone >= skeleton_.bones.size() || !std::isfinite(time) || time < 0.0 ||
        !finite_vec3(value)) return false;
    auto* clip = find_clip_mutable(name);
    if (!clip) return false;
    AnimationClip candidate = *clip;
    auto track = std::find_if(candidate.tracks.begin(), candidate.tracks.end(),
        [bone](const BoneAnimationTrack& item) { return item.bone_index == bone; });
    if (track == candidate.tracks.end()) {
        candidate.tracks.push_back(BoneAnimationTrack{});
        track = std::prev(candidate.tracks.end());
        track->bone_index = bone;
    }
    auto& keys = kind == KeyKind::Translation ? track->translations : track->scales;
    auto position = std::lower_bound(keys.begin(), keys.end(), time,
        [](const VectorKey& key, double t) { return key.time < t; });
    if (position != keys.end() && position->time == time) position->value = value;
    else keys.insert(position, VectorKey{time, value});
    if (!candidate.valid(skeleton_.bones.size())) return false;
    *clip = std::move(candidate);
    touch();
    return true;
}

bool AnimationDocument::set_translation_key(const std::string& clip, std::uint32_t bone,
                                             double time, const Vec3& value) {
    return set_vector_key(clip, bone, time, value, KeyKind::Translation);
}

bool AnimationDocument::set_scale_key(const std::string& clip, std::uint32_t bone,
                                      double time, const Vec3& value) {
    return set_vector_key(clip, bone, time, value, KeyKind::Scale);
}

bool AnimationDocument::set_rotation_key(const std::string& name, std::uint32_t bone,
                                          double time, const Quaternion& value) {
    if (bone >= skeleton_.bones.size() || !std::isfinite(time) || time < 0.0 ||
        !std::isfinite(value.x) || !std::isfinite(value.y) ||
        !std::isfinite(value.z) || !std::isfinite(value.w) ||
        value.length() <= 1.0e-6F) return false;
    auto* clip = find_clip_mutable(name);
    if (!clip) return false;
    AnimationClip candidate = *clip;
    auto track = std::find_if(candidate.tracks.begin(), candidate.tracks.end(),
        [bone](const BoneAnimationTrack& item) { return item.bone_index == bone; });
    if (track == candidate.tracks.end()) {
        candidate.tracks.push_back(BoneAnimationTrack{});
        track = std::prev(candidate.tracks.end());
        track->bone_index = bone;
    }
    const Quaternion normalized = value.normalized();
    auto position = std::lower_bound(track->rotations.begin(), track->rotations.end(), time,
        [](const RotationKey& key, double t) { return key.time < t; });
    if (position != track->rotations.end() && position->time == time)
        position->value = normalized;
    else track->rotations.insert(position, RotationKey{time, normalized});
    if (!candidate.valid(skeleton_.bones.size())) return false;
    *clip = std::move(candidate);
    touch();
    return true;
}

bool AnimationDocument::remove_key(const std::string& name, std::uint32_t bone,
                                   std::size_t index, AnimationKeyKind kind) {
    auto* clip = find_clip_mutable(name);
    if (!clip) return false;
    AnimationClip candidate = *clip;
    auto track = std::find_if(candidate.tracks.begin(), candidate.tracks.end(),
        [bone](const BoneAnimationTrack& item) { return item.bone_index == bone; });
    if (track == candidate.tracks.end()) return false;
    switch (kind) {
    case AnimationKeyKind::Translation:
        if (index >= track->translations.size()) return false;
        track->translations.erase(track->translations.begin() + static_cast<std::ptrdiff_t>(index));
        break;
    case AnimationKeyKind::Rotation:
        if (index >= track->rotations.size()) return false;
        track->rotations.erase(track->rotations.begin() + static_cast<std::ptrdiff_t>(index));
        break;
    case AnimationKeyKind::Scale:
        if (index >= track->scales.size()) return false;
        track->scales.erase(track->scales.begin() + static_cast<std::ptrdiff_t>(index));
        break;
    default: return false;
    }
    if (track->translations.empty() && track->rotations.empty() && track->scales.empty())
        candidate.tracks.erase(track);
    *clip = std::move(candidate);
    touch();
    return true;
}

bool AnimationDocument::erase_clip(const std::string& name) {
    const auto found = std::find_if(clips_.begin(), clips_.end(),
        [&name](const AnimationClip& clip) { return clip.name == name; });
    if (found == clips_.end()) return false;
    clips_.erase(found);
    if (selected_clip_ == name)
        selected_clip_ = clips_.empty() ? std::string{} : clips_.front().name;
    touch();
    return true;
}

void AnimationDocument::touch() noexcept {
    if (revision_ != std::numeric_limits<std::uint64_t>::max()) ++revision_;
    modified_ = true;
}

bool AnimationDocument::modified() const noexcept { return modified_; }
std::uint64_t AnimationDocument::revision() const noexcept { return revision_; }
void AnimationDocument::mark_saved() noexcept { modified_ = false; }

} // namespace mo2::editor
