#include "mo2/net/dedicated_server.hpp"
#include <algorithm>
#include <cmath>

namespace mo2::net {
namespace {
bool finite_vec3(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
}
DedicatedServerSession::DedicatedServerSession(DedicatedServerConfig config)
    : config_(config) {
    if (config_.max_clients == 0) config_.max_clients = 1;
    if (!std::isfinite(config_.max_input_displacement) ||
        config_.max_input_displacement <= 0.0F)
        config_.max_input_displacement = 1.0F;
}
bool DedicatedServerSession::connect(ClientNetId client) {
    if (client == 0 || clients_.contains(client) ||
        clients_.size() >= config_.max_clients) return false;
    clients_.emplace(client, ClientState{});
    return true;
}
bool DedicatedServerSession::disconnect(ClientNetId client) noexcept {
    if (clients_.erase(client) == 0) return false;
    for (auto it = entities_.begin(); it != entities_.end();) {
        if (it->second.owner == client) it = entities_.erase(it);
        else ++it;
    }
    return true;
}
bool DedicatedServerSession::register_entity(
    ClientNetId owner, const ReplicatedEntityState& initial) {
    if (!connected(owner) || !valid_state(initial) ||
        entities_.contains(initial.entity)) return false;
    entities_.emplace(initial.entity, EntityRecord{owner, initial});
    return true;
}
bool DedicatedServerSession::unregister_entity(EntityNetId entity) noexcept {
    return entities_.erase(entity) != 0;
}
bool DedicatedServerSession::submit_input(ClientNetId client, EntityNetId entity,
                                           const ServerInput& input) noexcept {
    auto c = clients_.find(client);
    auto e = entities_.find(entity);
    if (c == clients_.end() || e == entities_.end() ||
        e->second.owner != client || input.tick == 0 ||
        input.tick <= c->second.last_input_tick || !finite_vec3(input.displacement))
        return false;
    const auto& d = input.displacement;
    const float length_sq = d.x*d.x + d.y*d.y + d.z*d.z;
    const float limit = config_.max_input_displacement;
    if (!std::isfinite(length_sq) || length_sq > limit*limit) return false;
    auto& state = e->second.state;
    const Vec3 next = state.transform.position + d;
    if (!finite_vec3(next)) return false;
    state.transform.position = next;
    ++state.sequence;
    c->second.last_input_tick = input.tick;
    return true;
}
bool DedicatedServerSession::set_entity_state(
    const ReplicatedEntityState& state) noexcept {
    auto it = entities_.find(state.entity);
    if (it == entities_.end() || !valid_state(state) ||
        state.sequence <= it->second.state.sequence ||
        state.server_time < it->second.state.server_time) return false;
    it->second.state = state;
    return true;
}
bool DedicatedServerSession::get_entity_state(
    EntityNetId entity, ReplicatedEntityState& output) const noexcept {
    const auto it = entities_.find(entity);
    if (it == entities_.end()) return false;
    output = it->second.state;
    return true;
}
std::vector<ReplicatedEntityState> DedicatedServerSession::snapshot_for(
    ClientNetId client) const {
    std::vector<ReplicatedEntityState> result;
    if (!connected(client)) return result;
    result.reserve(entities_.size());
    for (const auto& entry : entities_) result.push_back(entry.second.state);
    std::sort(result.begin(), result.end(),
        [](const auto& a, const auto& b) { return a.entity < b.entity; });
    return result;
}
bool DedicatedServerSession::connected(ClientNetId client) const noexcept {
    return clients_.contains(client);
}
} // namespace mo2::net
