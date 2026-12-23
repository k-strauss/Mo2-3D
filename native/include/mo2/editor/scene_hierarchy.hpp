#pragma once

#include "mo2/core/scene.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace mo2::editor {

struct HierarchyItem {
    EntityId entity{0};
    std::optional<EntityId> parent{};
    std::size_t depth{0};
    std::string name;
    bool active{true};
};

struct EntityInspector {
    EntityId entity{0};
    std::string name;
    bool active{true};
    Transform local_transform{};
    std::optional<EntityId> parent{};
    std::size_t child_count{0};
};

// Modèle natif de hiérarchie et d'inspection, indépendant du toolkit GUI.
class SceneHierarchy {
public:
    std::vector<HierarchyItem> build(const Scene& scene) const;
    std::optional<EntityInspector> inspect(const Scene& scene, EntityId entity) const;

    bool select(const Scene& scene, EntityId entity) noexcept;
    void clear_selection() noexcept;
    std::optional<EntityId> selected() const noexcept;

    bool rename(Scene& scene, EntityId entity, std::string name) const;
    bool set_active(Scene& scene, EntityId entity, bool active) const noexcept;
    bool set_transform(Scene& scene, EntityId entity, const Transform& transform) const noexcept;
    bool reparent(Scene& scene, EntityId entity, EntityId new_parent) const;
    bool unparent(Scene& scene, EntityId entity) const;

private:
    std::optional<EntityId> selected_{};
};

} // namespace mo2::editor
