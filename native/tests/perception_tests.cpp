#include "mo2/ai/perception.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

int main() {
    using namespace mo2::ai;
    PerceptionObserver observer;
    observer.id = 1;
    observer.team = 1;
    observer.position = {0.0F, 0.0F, 0.0F};
    observer.forward = {0.0F, 0.0F, 1.0F};

    PerceptionSettings settings;
    settings.view_distance = 10.0F;
    settings.field_of_view_degrees = 90.0F;
    settings.memory_duration = 2.0F;

    std::vector<PerceptionTarget> targets{
        {2, 2, {0.0F, 0.0F, 5.0F}, true},
        {3, 2, {5.0F, 0.0F, 0.0F}, true},
        {4, 1, {0.0F, 0.0F, 3.0F}, true},
        {5, 2, {0.0F, 0.0F, 20.0F}, true}
    };

    PerceptionSystem perception;
    assert(perception.update(observer, targets, settings, 0.016F));
    assert(perception.results().size() == 1);
    assert(perception.find(2) != nullptr);
    assert(perception.find(2)->currently_visible);
    assert(perception.find(3) == nullptr);

    const auto blocked = [](const mo2::Vec3&, const mo2::Vec3&) { return false; };
    assert(perception.update(observer, targets, settings, 0.5F, blocked));
    assert(perception.find(2) != nullptr);
    assert(!perception.find(2)->currently_visible);
    assert(std::fabs(perception.find(2)->time_since_seen - 0.5F) < 0.001F);

    targets[0].position = {0.0F, 0.0F, 4.0F};
    assert(perception.update(observer, targets, settings, 0.1F));
    assert(perception.find(2)->currently_visible);
    assert(std::fabs(perception.find(2)->last_known_position.z - 4.0F) < 0.001F);

    assert(perception.update(observer, {}, settings, 1.0F));
    assert(perception.find(2) != nullptr);
    assert(perception.update(observer, {}, settings, 1.0F));
    assert(perception.find(2) == nullptr);

    settings.field_of_view_degrees = 0.0F;
    assert(!perception.update(observer, targets, settings, 0.016F));
    settings.field_of_view_degrees = 360.0F;
    observer.forward = {};
    assert(!perception.update(observer, targets, settings, 0.016F));
    observer.forward = {0.0F, 0.0F, 1.0F};
    assert(!perception.update(observer, targets, settings, std::numeric_limits<float>::quiet_NaN()));

    settings.detect_same_team = true;
    assert(perception.update(observer, targets, settings, 0.0F));
    assert(perception.find(4) != nullptr);
    perception.clear();
    assert(perception.results().empty());
    return 0;
}
