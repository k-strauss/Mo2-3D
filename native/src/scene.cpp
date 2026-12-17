#include "mo2/core/scene.hpp"

#include <utility>

namespace mo2 {

EntityId Scene::create_entity(std::string name) {
    const EntityId id = next_id_++;
    entities_.emplace(id, Entity{id, std::move(name), true, {}});
    return id;
}

bool Scene::destroy_entity(EntityId id) {
    return entities_.erase(id) != 0;
}

Entity* Scene::find_entity(EntityId id) noexcept {
    const auto found = entities_.find(id);
    return found == entities_.end() ? nullptr : &found->second;
}

const Entity* Scene::find_entity(EntityId id) const noexcept {
    const auto found = entities_.find(id);
    return found == entities_.end() ? nullptr : &found->second;
}

std::size_t Scene::entity_count() const noexcept {
    return entities_.size();
}

} // namespace mo2
