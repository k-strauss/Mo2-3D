#include "mo2/save/save_game.hpp"
#include <cassert>
#include <cmath>
#include <filesystem>
int main() {
    using namespace mo2;
    Scene scene;
    const auto root=scene.create_entity("Root entity");
    const auto child=scene.create_entity("Child \"one\"");
    scene.find_entity(root)->transform.position={1.25F,2.0F,-3.0F};
    scene.find_entity(child)->active=false;
    scene.find_entity(child)->transform.scale={2,2,2};
    assert(scene.set_parent(child,root));
    save::SaveGameData data;
    assert(save::capture_scene(scene,data,"Demo save",1234));
    assert(data.entities.size()==2);
    const auto path=std::filesystem::temp_directory_path()/"mo2_phase84_test.save";
    assert(save::save_to_file(path,data));
    save::SaveGameData loaded;
    assert(save::load_from_file(path,loaded));
    assert(loaded.title=="Demo save" && loaded.play_time_seconds==1234);
    assert(loaded.entities.size()==2);
    std::unique_ptr<Scene> restored;
    assert(save::restore_scene(loaded,restored));
    assert(restored && restored->entity_count()==2);
    const auto ids=restored->entity_ids();
    const Entity* restored_root=restored->find_entity(ids[0]);
    const Entity* restored_child=restored->find_entity(ids[1]);
    assert(restored_root && restored_child);
    assert(restored_root->name=="Root entity");
    assert(restored_child->name=="Child \"one\"");
    assert(!restored_child->active);
    assert(restored_child->parent.has_value());
    assert(std::fabs(restored_root->transform.position.x-1.25F)<0.0001F);
    auto invalid=loaded;
    invalid.entities[1].parent=999999;
    assert(!save::valid_save(invalid));
    std::filesystem::remove(path);
    return 0;
}
