#include "mo2/save/save_game.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace mo2::save {
namespace {
bool finite_vec(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
bool valid_transform(const Transform& t) noexcept {
    return finite_vec(t.position) && finite_vec(t.rotation) && finite_vec(t.scale);
}
}
bool valid_save(const SaveGameData& d, SaveGameLimits l) {
    if (d.title.size() > l.max_title_bytes || d.entities.size() > l.max_entities)
        return false;
    std::unordered_set<EntityId> ids;
    ids.reserve(d.entities.size());
    for (const auto& e : d.entities) {
        if (e.id == 0 || e.name.size() > l.max_name_bytes ||
            !valid_transform(e.transform) || !ids.insert(e.id).second)
            return false;
    }
    for (const auto& e : d.entities)
        if (e.parent != 0 && (!ids.contains(e.parent) || e.parent == e.id))
            return false;
    for (const auto& e : d.entities) {
        EntityId cursor=e.parent;
        std::size_t depth=0;
        while (cursor != 0) {
            if (++depth > d.entities.size()) return false;
            auto it=std::find_if(d.entities.begin(), d.entities.end(),
                [cursor](const auto& candidate){ return candidate.id==cursor; });
            if (it==d.entities.end()) return false;
            cursor=it->parent;
        }
    }
    return true;
}
bool capture_scene(const Scene& scene, SaveGameData& output,
                   std::string title, std::uint64_t play_time) {
    SaveGameData candidate;
    candidate.title=std::move(title);
    candidate.play_time_seconds=play_time;
    for (EntityId id : scene.entity_ids()) {
        const Entity* e=scene.find_entity(id);
        if (!e) return false;
        candidate.entities.push_back({e->id,e->name,e->active,e->transform,
                                      e->parent.value_or(0)});
    }
    if (!valid_save(candidate)) return false;
    output=std::move(candidate);
    return true;
}
bool restore_scene(const SaveGameData& data, std::unique_ptr<Scene>& output,
                   SaveGameLimits limits) {
    if (!valid_save(data,limits)) return false;
    auto scene=std::make_unique<Scene>();
    std::unordered_map<EntityId,EntityId> remap;
    remap.reserve(data.entities.size());
    for (const auto& saved : data.entities) {
        const EntityId id=scene->create_entity(saved.name);
        Entity* e=scene->find_entity(id);
        e->active=saved.active;
        e->transform=saved.transform;
        remap.emplace(saved.id,id);
    }
    for (const auto& saved : data.entities) {
        if (saved.parent == 0) continue;
        if (!scene->set_parent(remap.at(saved.id),remap.at(saved.parent)))
            return false;
    }
    output=std::move(scene);
    return true;
}
bool save_to_file(const std::filesystem::path& path,
                  const SaveGameData& data, SaveGameLimits limits) {
    if (path.empty() || !valid_save(data,limits)) return false;
    auto temp=path;
    temp += ".tmp";
    {
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);
        if (!out) return false;
        out << "MO2SAVE " << kSaveFormatVersion << '\n'
            << std::quoted(data.title) << ' ' << data.play_time_seconds << ' '
            << data.entities.size() << '\n';
        out << std::setprecision(std::numeric_limits<float>::max_digits10);
        for (const auto& e : data.entities) {
            out << e.id << ' ' << e.parent << ' ' << (e.active?1:0) << ' '
                << std::quoted(e.name) << ' '
                << e.transform.position.x << ' ' << e.transform.position.y << ' ' << e.transform.position.z << ' '
                << e.transform.rotation.x << ' ' << e.transform.rotation.y << ' ' << e.transform.rotation.z << ' '
                << e.transform.scale.x << ' ' << e.transform.scale.y << ' ' << e.transform.scale.z << '\n';
        }
        out.flush();
        if (!out) { out.close(); std::error_code ec; std::filesystem::remove(temp,ec); return false; }
    }
    std::error_code ec;
    std::filesystem::rename(temp,path,ec);
    if (ec) { std::filesystem::remove(temp,ec); return false; }
    return true;
}
bool load_from_file(const std::filesystem::path& path,
                    SaveGameData& output, SaveGameLimits limits) {
    if (path.empty()) return false;
    std::ifstream in(path,std::ios::binary);
    if (!in) return false;
    std::string magic;
    std::uint32_t version=0;
    if (!(in>>magic>>version) || magic!="MO2SAVE" || version!=kSaveFormatVersion)
        return false;
    SaveGameData candidate;
    std::size_t count=0;
    if (!(in>>std::quoted(candidate.title)>>candidate.play_time_seconds>>count) ||
        count>limits.max_entities || candidate.title.size()>limits.max_title_bytes)
        return false;
    candidate.entities.reserve(count);
    for (std::size_t i=0;i<count;++i) {
        SaveGameEntity e;
        int active=0;
        if (!(in>>e.id>>e.parent>>active>>std::quoted(e.name)
              >>e.transform.position.x>>e.transform.position.y>>e.transform.position.z
              >>e.transform.rotation.x>>e.transform.rotation.y>>e.transform.rotation.z
              >>e.transform.scale.x>>e.transform.scale.y>>e.transform.scale.z))
            return false;
        if (active!=0 && active!=1) return false;
        e.active=active==1;
        candidate.entities.push_back(std::move(e));
    }
    in>>std::ws;
    if (!in.eof() || !valid_save(candidate,limits)) return false;
    output=std::move(candidate);
    return true;
}
} // namespace mo2::save
