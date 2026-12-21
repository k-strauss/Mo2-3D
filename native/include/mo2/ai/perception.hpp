#pragma once

#include "mo2/core/math.hpp"

#include <cstdint>
#include <functional>
#include <vector>

namespace mo2::ai {

struct PerceptionObserver {
    std::uint32_t id{0};
    std::uint32_t team{0};
    Vec3 position{};
    Vec3 forward{0.0F, 0.0F, 1.0F};
};

struct PerceptionTarget {
    std::uint32_t id{0};
    std::uint32_t team{0};
    Vec3 position{};
    bool enabled{true};
};

struct PerceptionSettings {
    float view_distance{20.0F};
    float field_of_view_degrees{120.0F};
    float memory_duration{5.0F};
    bool detect_same_team{false};
};

struct PerceivedTarget {
    std::uint32_t id{0};
    Vec3 last_known_position{};
    float distance{0.0F};
    float time_since_seen{0.0F};
    bool currently_visible{false};
};

using LineOfSightQuery = std::function<bool(const Vec3&, const Vec3&)>;

bool is_valid_perception_settings(const PerceptionSettings& settings) noexcept;

class PerceptionSystem {
public:
    bool update(const PerceptionObserver& observer,
                const std::vector<PerceptionTarget>& targets,
                const PerceptionSettings& settings,
                float delta_seconds,
                const LineOfSightQuery& line_of_sight = {});
    const std::vector<PerceivedTarget>& results() const noexcept { return results_; }
    const PerceivedTarget* find(std::uint32_t target_id) const noexcept;
    void clear() noexcept { results_.clear(); }

private:
    std::vector<PerceivedTarget> results_;
};

} // namespace mo2::ai
