#include "mo2/editor/viewport.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace mo2;
using namespace mo2::editor;

int main() {
    EditorViewport viewport;
    assert(viewport.width() == 1280 && viewport.height() == 720);
    assert(!viewport.resize(0, 720));
    assert(viewport.resize(1920, 1080));
    assert(std::fabs(viewport.camera().aspect_ratio - (16.0F / 9.0F)) < 0.001F);

    assert(viewport.set_clear_color({0.1F, 0.2F, 0.3F, 1.0F}));
    assert(!viewport.set_clear_color({0.1F, 1.2F, 0.3F, 1.0F}));

    Scene scene;
    const EntityId root = scene.create_entity("Root");
    const EntityId child = scene.create_entity("Child");
    const EntityId hidden = scene.create_entity("Hidden");
    assert(scene.set_parent(child, root));
    scene.find_entity(root)->transform.position = {1.0F, 0.0F, 0.0F};
    scene.find_entity(child)->transform.position = {0.0F, 2.0F, -5.0F};
    scene.find_entity(hidden)->active = false;

    assert(viewport.select_entity(scene, child));
    assert(!viewport.select_entity(scene, 999999));
    const auto frame = viewport.build_frame(scene);
    assert(frame.width == 1920 && frame.height == 1080);
    assert(frame.draw_items.size() == 2);
    assert(frame.draw_items[0].entity == root);
    assert(frame.draw_items[1].entity == child);
    assert(frame.draw_items[1].selected);
    assert(std::fabs(frame.draw_items[1].world_matrix.at(0, 3) - 1.0F) < 0.001F);
    assert(std::fabs(frame.draw_items[1].world_matrix.at(1, 3) - 2.0F) < 0.001F);

    Ray ray;
    assert(viewport.screen_point_to_ray(960.0F, 540.0F, ray));
    assert(ray.direction.z < -0.9F);
    assert(!viewport.screen_point_to_ray(-1.0F, 0.0F, ray));

    viewport.clear_selection();
    assert(!viewport.selected_entity());
    assert(!viewport.build_frame(scene).draw_items[1].selected);

    std::cout << "Mo2-3D editor viewport tests passed\n";
}
