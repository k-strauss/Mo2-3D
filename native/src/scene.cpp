#include "mo2/core/scene.hpp"

#include <algorithm>
#include <utility>

namespace mo2 {

EntityId Scene::create_entity(std::string name) {
    const EntityId id = next_id_++;
    entities_.emplace(id, Entity{id, std::move(name), true, {}, std::nullopt, {}});
    return id;
}

bool Scene::destroy_entity(EntityId id) {
    auto found = entities_.find(id);
    if (found == entities_.end()) return false;

    if (found->second.parent) {
        auto parent = entities_.find(*found->second.parent);
        if (parent != entities_.end()) {
            auto& siblings = parent->second.children;
            siblings.erase(std::remove(siblings.begin(), siblings.end(), id), siblings.end());
        }
    }

    // Children survive as roots and retain their local transforms.
    for (const EntityId child_id : found->second.children) {
        auto child = entities_.find(child_id);
        if (child != entities_.end()) child->second.parent.reset();
    }
    entities_.erase(found);
    return true;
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

std::vector<EntityId> Scene::entity_ids() const {
    std::vector<EntityId> ids;
    ids.reserve(entities_.size());
    for (const auto& entry : entities_) ids.push_back(entry.first);
    std::sort(ids.begin(), ids.end());
    return ids;
}

bool Scene::set_parent(EntityId child_id, EntityId parent_id) {
    if (child_id == parent_id) return false;
    auto child = entities_.find(child_id);
    auto parent = entities_.find(parent_id);
    if (child == entities_.end() || parent == entities_.end()) return false;

    // Walking upward from the proposed parent detects cycles before changing anything.
    auto cursor = parent_id;
    while (true) {
        if (cursor == child_id) return false;
        const auto current = entities_.find(cursor);
        if (current == entities_.end() || !current->second.parent) break;
        cursor = *current->second.parent;
    }

    if (child->second.parent == parent_id) return true;

    if (child->second.parent) {
        auto old_parent = entities_.find(*child->second.parent);
        if (old_parent != entities_.end()) {
            auto& siblings = old_parent->second.children;
            siblings.erase(std::remove(siblings.begin(), siblings.end(), child_id), siblings.end());
        }
    }

    parent->second.children.push_back(child_id);
    child->second.parent = parent_id;
    return true;
}

bool Scene::clear_parent(EntityId child_id) {
    auto child = entities_.find(child_id);
    if (child == entities_.end()) return false;
    if (!child->second.parent) return true;

    auto parent = entities_.find(*child->second.parent);
    if (parent != entities_.end()) {
        auto& siblings = parent->second.children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), child_id), siblings.end());
    }
    child->second.parent.reset();
    return true;
}

std::optional<EntityId> Scene::parent_of(EntityId child_id) const noexcept {
    const auto child = entities_.find(child_id);
    if (child == entities_.end()) return std::nullopt;
    return child->second.parent;
}

const std::vector<EntityId>* Scene::children_of(EntityId parent_id) const noexcept {
    const auto parent = entities_.find(parent_id);
    return parent == entities_.end() ? nullptr : &parent->second.children;
}

std::optional<Mat4> Scene::world_matrix(EntityId id) const noexcept {
    return world_matrix_impl(id);
}

std::optional<Mat4> Scene::world_matrix_impl(EntityId id) const noexcept {
    const auto found = entities_.find(id);
    if (found == entities_.end()) return std::nullopt;
    const Mat4 local = found->second.transform.matrix();
    if (!found->second.parent) return local;

    const auto parent_world = world_matrix_impl(*found->second.parent);
    if (!parent_world) return std::nullopt;
    return *parent_world * local;
}

} // namespace mo2
