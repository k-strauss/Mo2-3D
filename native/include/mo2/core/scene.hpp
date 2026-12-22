#pragma once

#include "mo2/core/math.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace mo2 {

using EntityId = std::uint64_t;

struct Entity {
    EntityId id{0};
    std::string name;
    bool active{true};
    Transform transform{};
    std::optional<EntityId> parent{};
    std::vector<EntityId> children{};
};

class Scene {
public:
    EntityId create_entity(std::string name);
    bool destroy_entity(EntityId id);
    Entity* find_entity(EntityId id) noexcept;
    const Entity* find_entity(EntityId id) const noexcept;
    std::size_t entity_count() const noexcept;
    std::vector<EntityId> entity_ids() const;

    // Hierarchy links are kept bidirectionally consistent. A null parent means root.
    bool set_parent(EntityId child, EntityId parent);
    bool clear_parent(EntityId child);
    std::optional<EntityId> parent_of(EntityId child) const noexcept;
    const std::vector<EntityId>* children_of(EntityId parent) const noexcept;

    // Returns parent_world * local_transform; invalid IDs return nullopt.
    std::optional<Mat4> world_matrix(EntityId id) const noexcept;

private:
    std::optional<Mat4> world_matrix_impl(EntityId id) const noexcept;

    EntityId next_id_{1};
    std::unordered_map<EntityId, Entity> entities_;
};

} // namespace mo2
