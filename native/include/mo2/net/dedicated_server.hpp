#pragma once
#include "mo2/net/replication.hpp"
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace mo2::net {
using ClientNetId = std::uint64_t;

struct ServerInput {
    std::uint32_t tick{0};
    Vec3 displacement{};
};

struct DedicatedServerConfig {
    std::size_t max_clients{32};
    float max_input_displacement{1.0F};
};

class DedicatedServerSession {
public:
    explicit DedicatedServerSession(DedicatedServerConfig config = {});
    bool connect(ClientNetId client);
    bool disconnect(ClientNetId client) noexcept;
    bool register_entity(ClientNetId owner, const ReplicatedEntityState& initial);
    bool unregister_entity(EntityNetId entity) noexcept;
    bool submit_input(ClientNetId client, EntityNetId entity,
                      const ServerInput& input) noexcept;
    bool set_entity_state(const ReplicatedEntityState& state) noexcept;
    bool get_entity_state(EntityNetId entity,
                          ReplicatedEntityState& output) const noexcept;
    std::vector<ReplicatedEntityState> snapshot_for(ClientNetId client) const;
    std::size_t client_count() const noexcept { return clients_.size(); }
    std::size_t entity_count() const noexcept { return entities_.size(); }
    bool connected(ClientNetId client) const noexcept;
private:
    struct ClientState { std::uint32_t last_input_tick{0}; };
    struct EntityRecord {
        ClientNetId owner{0};
        ReplicatedEntityState state{};
    };
    DedicatedServerConfig config_;
    std::unordered_map<ClientNetId, ClientState> clients_;
    std::unordered_map<EntityNetId, EntityRecord> entities_;
};
} // namespace mo2::net
