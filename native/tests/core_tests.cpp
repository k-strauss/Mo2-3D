#include "mo2/core/scene.hpp"
#include "mo2/render/opengl_renderer.hpp"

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

    mo2::MeshData triangle;
    triangle.vertices.resize(3);
    triangle.indices = {0, 1, 2};
    assert(mo2::is_valid_mesh(triangle));
    triangle.indices = {0, 1, 3};
    assert(!mo2::is_valid_mesh(triangle));
    triangle.indices = {0, 1};
    assert(!mo2::is_valid_mesh(triangle));
    triangle.indices = {0, 1, 2, 0};
    assert(!mo2::is_valid_mesh(triangle));
    mo2::GpuMesh empty_gpu_mesh;
    assert(!empty_gpu_mesh.valid());
    return 0;
}
