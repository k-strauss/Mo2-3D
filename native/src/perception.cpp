#include "mo2/ai/perception.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace mo2::ai {
namespace {
bool finite_vec(const Vec3& value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
float dot(const Vec3& a, const Vec3& b) noexcept {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
float distance(const Vec3& a, const Vec3& b) noexcept {
    const Vec3 delta{a.x-b.x, a.y-b.y, a.z-b.z};
    return std::sqrt(dot(delta, delta));
}
}

bool is_valid_perception_settings(const PerceptionSettings& settings) noexcept {
    return std::isfinite(settings.view_distance) && settings.view_distance > 0.0F &&
           std::isfinite(settings.field_of_view_degrees) &&
           settings.field_of_view_degrees > 0.0F && settings.field_of_view_degrees <= 360.0F &&
           std::isfinite(settings.memory_duration) && settings.memory_duration >= 0.0F;
}

bool PerceptionSystem::update(const PerceptionObserver& observer,
                              const std::vector<PerceptionTarget>& targets,
                              const PerceptionSettings& settings,
                              float delta_seconds,
                              const LineOfSightQuery& line_of_sight) {
    if (!is_valid_perception_settings(settings) || !finite_vec(observer.position) ||
        !finite_vec(observer.forward) || !std::isfinite(delta_seconds) ||
        delta_seconds < 0.0F || delta_seconds > 1.0F) {
        return false;
    }

    const float forward_length = std::sqrt(dot(observer.forward, observer.forward));
    if (forward_length <= 1.0e-6F) return false;
    const Vec3 forward{observer.forward.x/forward_length,
                       observer.forward.y/forward_length,
                       observer.forward.z/forward_length};
    const float half_angle = settings.field_of_view_degrees * 0.008726646259971648F;
    const float minimum_dot = std::cos(half_angle);

    for (auto& remembered : results_) {
        remembered.currently_visible = false;
        remembered.time_since_seen += delta_seconds;
    }

    std::unordered_set<std::uint32_t> seen_ids;
    for (const auto& target : targets) {
        if (!target.enabled || target.id == observer.id ||
            (!settings.detect_same_team && target.team == observer.team) ||
            !finite_vec(target.position) || !seen_ids.insert(target.id).second) {
            continue;
        }
        const Vec3 offset{target.position.x-observer.position.x,
                          target.position.y-observer.position.y,
                          target.position.z-observer.position.z};
        const float range = std::sqrt(dot(offset, offset));
        if (!std::isfinite(range) || range > settings.view_distance) continue;
        const float facing = range <= 1.0e-6F ? 1.0F : dot(forward, offset) / range;
        if (facing < minimum_dot) continue;
        if (line_of_sight && !line_of_sight(observer.position, target.position)) continue;

        auto found = std::find_if(results_.begin(), results_.end(),
            [&target](const PerceivedTarget& item) { return item.id == target.id; });
        if (found == results_.end()) {
            results_.push_back({target.id, target.position, range, 0.0F, true});
        } else {
            found->last_known_position = target.position;
            found->distance = range;
            found->time_since_seen = 0.0F;
            found->currently_visible = true;
        }
    }

    results_.erase(std::remove_if(results_.begin(), results_.end(),
        [&settings](const PerceivedTarget& item) {
            return !item.currently_visible && item.time_since_seen > settings.memory_duration;
        }), results_.end());
    std::sort(results_.begin(), results_.end(),
        [](const PerceivedTarget& a, const PerceivedTarget& b) {
            if (a.distance != b.distance) return a.distance < b.distance;
            return a.id < b.id;
        });
    return true;
}

const PerceivedTarget* PerceptionSystem::find(std::uint32_t target_id) const noexcept {
    const auto found = std::find_if(results_.begin(), results_.end(),
        [target_id](const PerceivedTarget& item) { return item.id == target_id; });
    return found == results_.end() ? nullptr : &*found;
}

} // namespace mo2::ai
