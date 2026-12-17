#include "mo2/core/scene.hpp"

#include <cassert>

int main() {
    mo2::Vec3 a{1.0F, 2.0F, 3.0F};
    mo2::Vec3 b{2.0F, 3.0F, 4.0F};
    assert((a + b) == mo2::Vec3{3.0F, 5.0F, 7.0F});

    mo2::Scene scene;
    const auto player = scene.create_entity("Joueur");
    assert(scene.entity_count() == 1);

    auto* entity = scene.find_entity(player);
    assert(entity != nullptr);
    assert(entity->name == "Joueur");
    entity->transform.position = {10.0F, 0.0F, 5.0F};
    assert(scene.find_entity(player)->transform.position.x == 10.0F);

    assert(scene.destroy_entity(player));
    assert(!scene.destroy_entity(player));
    assert(scene.find_entity(player) == nullptr);
    assert(scene.entity_count() == 0);
    return 0;
}
