#include "mo2/editor/scene_hierarchy.hpp"

#include <cmath>
#include <unordered_set>
#include <utility>

namespace mo2::editor {
namespace {
bool finite_vec(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
}

std::vector<HierarchyItem> SceneHierarchy::build(const Scene& scene) const {
    std::vector<HierarchyItem> result;
    result.reserve(scene.entity_count());
    std::unordered_set<EntityId> visited;
    const auto visit = [&](const auto& self, EntityId id, std::size_t depth) -> void {
        if (!visited.insert(id).second) return;
        const Entity* entity = scene.find_entity(id);
        if (!entity) return;
        result.push_back({id, entity->parent, depth, entity->name, entity->active});
        for (const EntityId child : entity->children) self(self, child, depth + 1);
    };
    for (const EntityId id : scene.entity_ids()) {
        const Entity* entity = scene.find_entity(id);
        if (entity && !entity->parent) visit(visit, id, 0);
    }
    // Include any orphaned/corrupt nodes rather than silently hiding them.
    for (const EntityId id : scene.entity_ids()) visit(visit, id, 0);
    return result;
}

std::optional<EntityInspector> SceneHierarchy::inspect(const Scene& scene, EntityId id) const {
    const Entity* entity = scene.find_entity(id);
    if (!entity) return std::nullopt;
    return EntityInspector{id, entity->name, entity->active, entity->transform,
                           entity->parent, entity->children.size()};
}

bool SceneHierarchy::select(const Scene& scene, EntityId id) noexcept {
    if (!scene.find_entity(id)) return false;
    selected_ = id;
    return true;
}
void SceneHierarchy::clear_selection() noexcept { selected_.reset(); }
std::optional<EntityId> SceneHierarchy::selected() const noexcept { return selected_; }

bool SceneHierarchy::rename(Scene& scene, EntityId id, std::string name) const {
    Entity* entity = scene.find_entity(id);
    if (!entity || name.empty()) return false;
    entity->name = std::move(name);
    return true;
}
bool SceneHierarchy::set_active(Scene& scene, EntityId id, bool active) const noexcept {
    Entity* entity = scene.find_entity(id);
    if (!entity) return false;
    entity->active = active;
    return true;
}
bool SceneHierarchy::set_transform(Scene& scene, EntityId id, const Transform& transform) const noexcept {
    Entity* entity = scene.find_entity(id);
    if (!entity || !finite_vec(transform.position) || !finite_vec(transform.rotation) ||
        !finite_vec(transform.scale)) return false;
    entity->transform = transform;
    return true;
}
bool SceneHierarchy::reparent(Scene& scene, EntityId id, EntityId parent) const {
    return scene.set_parent(id, parent);
}
bool SceneHierarchy::unparent(Scene& scene, EntityId id) const {
    return scene.clear_parent(id);
}
} // namespace mo2::editor
