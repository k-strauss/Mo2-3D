#pragma once

#include "mo2/core/math.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

namespace mo2 {

using EntityId = std::uint64_t;

struct Entity {
    EntityId id{0};
    std::string name;
    bool active{true};
    Transform transform{};
};

class Scene {
public:
    EntityId create_entity(std::string name);
    bool destroy_entity(EntityId id);
    Entity* find_entity(EntityId id) noexcept;
    const Entity* find_entity(EntityId id) const noexcept;
    std::size_t entity_count() const noexcept;

private:
    EntityId next_id_{1};
    std::unordered_map<EntityId, Entity> entities_;
};

} // namespace mo2
