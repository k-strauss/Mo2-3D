#pragma once
#include "mo2/core/math.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <unordered_map>
#include <vector>
namespace mo2::net {
using EntityNetId = std::uint64_t;
enum SnapshotField : std::uint16_t {
    PositionField = 1U << 0U, RotationField = 1U << 1U,
    ScaleField = 1U << 2U, VelocityField = 1U << 3U
};
struct ReplicatedEntityState {
    EntityNetId entity{0};
    std::uint32_t sequence{0};
    double server_time{0.0};
    Transform transform{};
    Vec3 velocity{};
};
struct QuantizedEntityDelta {
    EntityNetId entity{0};
    std::uint32_t sequence{0};
    double server_time{0.0};
    std::uint16_t fields{0};
    std::array<std::int32_t, 3> position{};
    std::array<std::int16_t, 3> rotation{};
    std::array<std::int16_t, 3> scale{};
    std::array<std::int16_t, 3> velocity{};
};
bool valid_state(const ReplicatedEntityState&) noexcept;
QuantizedEntityDelta make_delta(const ReplicatedEntityState& baseline,
                                const ReplicatedEntityState& current) noexcept;
bool apply_delta(const ReplicatedEntityState& baseline,
                 const QuantizedEntityDelta& delta,
                 ReplicatedEntityState& output) noexcept;
class SnapshotBuffer {
public:
    explicit SnapshotBuffer(std::size_t capacity = 32);
    bool push(const ReplicatedEntityState& state);
    bool sample(EntityNetId entity, double render_time,
                ReplicatedEntityState& output) const noexcept;
    std::size_t size(EntityNetId entity) const noexcept;
    void clear() noexcept { snapshots_.clear(); }
private:
    std::size_t capacity_;
    std::unordered_map<EntityNetId, std::deque<ReplicatedEntityState>> snapshots_;
};
struct PredictedInput {
    std::uint32_t tick{0};
    Vec3 displacement{};
};
class ClientPrediction {
public:
    explicit ClientPrediction(Vec3 initial_position = {}) noexcept
        : position_(initial_position) {}
    bool predict(const PredictedInput& input);
    bool reconcile(const Vec3& authoritative_position,
                   std::uint32_t acknowledged_tick) noexcept;
    const Vec3& position() const noexcept { return position_; }
    std::size_t pending_input_count() const noexcept { return pending_.size(); }
private:
    Vec3 position_{};
    std::deque<PredictedInput> pending_;
    std::uint32_t last_tick_{0};
};
} // namespace mo2::net
