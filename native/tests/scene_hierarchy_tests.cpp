#include "mo2/editor/scene_hierarchy.hpp"

#include <cassert>
#include <iostream>
#include <limits>

using namespace mo2;
using namespace mo2::editor;

int main() {
    Scene scene;
    const auto root = scene.create_entity("Root");
    const auto child = scene.create_entity("Child");
    const auto leaf = scene.create_entity("Leaf");
    assert(scene.set_parent(child, root));
    assert(scene.set_parent(leaf, child));

    SceneHierarchy hierarchy;
    const auto rows = hierarchy.build(scene);
    assert(rows.size() == 3);
    assert(rows[0].entity == root && rows[0].depth == 0);
    assert(rows[1].entity == child && rows[1].depth == 1);
    assert(rows[2].entity == leaf && rows[2].depth == 2);

    assert(hierarchy.select(scene, child));
    assert(hierarchy.selected() == child);
    auto info = hierarchy.inspect(scene, child);
    assert(info && info->name == "Child" && info->parent == root && info->child_count == 1);
    assert(hierarchy.rename(scene, child, "Player"));
    assert(hierarchy.set_active(scene, child, false));
    Transform transform;
    transform.position = {1.0F, 2.0F, 3.0F};
    assert(hierarchy.set_transform(scene, child, transform));
    info = hierarchy.inspect(scene, child);
    assert(info && info->name == "Player" && !info->active);
    assert((info->local_transform.position == Vec3{1.0F, 2.0F, 3.0F}));

    Transform invalid;
    invalid.position.x = std::numeric_limits<float>::quiet_NaN();
    assert(!hierarchy.set_transform(scene, child, invalid));
    assert(!hierarchy.reparent(scene, root, leaf)); // cycle rejected
    assert(hierarchy.unparent(scene, child));
    assert(!hierarchy.inspect(scene, 999999));
    hierarchy.clear_selection();
    assert(!hierarchy.selected());

    std::cout << "Mo2-3D scene hierarchy tests passed\n";
}
