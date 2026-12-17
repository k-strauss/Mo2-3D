#pragma once

#include "mo2/core/math.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace mo2::ai {

struct GridCell { int x{0}; int y{0}; bool operator==(const GridCell&) const = default; };
class NavigationGrid {
public:
    NavigationGrid(int width, int height, float cell_size = 1.0F);
    bool valid() const noexcept;
    bool set_walkable(GridCell cell, bool walkable) noexcept;
    bool walkable(GridCell cell) const noexcept;
    std::vector<GridCell> find_path(GridCell start, GridCell goal, bool allow_diagonal = true) const;
    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    float cell_size() const noexcept { return cell_size_; }
private:
    bool contains(GridCell cell) const noexcept;
    std::size_t index(GridCell cell) const noexcept;
    int width_{0}, height_{0};
    float cell_size_{1.0F};
    std::vector<bool> walkable_;
};

struct SteeringAgent {
    Vec3 position{};
    Vec3 velocity{};
    float max_speed{4.0F};
    float max_acceleration{12.0F};
    float arrival_radius{0.25F};
};
Vec3 seek(const SteeringAgent& agent, const Vec3& target) noexcept;
Vec3 flee(const SteeringAgent& agent, const Vec3& threat) noexcept;
Vec3 arrive(const SteeringAgent& agent, const Vec3& target) noexcept;
void integrate(SteeringAgent& agent, const Vec3& steering, float delta_seconds) noexcept;

enum class NodeStatus { Success, Failure, Running };
class BehaviorNode {
public:
    virtual ~BehaviorNode() = default;
    virtual NodeStatus tick(float delta_seconds) = 0;
};
class Action final : public BehaviorNode {
public:
    explicit Action(std::function<NodeStatus(float)> callback) : callback_(std::move(callback)) {}
    NodeStatus tick(float delta_seconds) override;
private:
    std::function<NodeStatus(float)> callback_;
};
class Composite final : public BehaviorNode {
public:
    enum class Kind { Sequence, Selector };
    explicit Composite(Kind kind) : kind_(kind) {}
    void add(std::function<NodeStatus(float)> child);
    NodeStatus tick(float delta_seconds) override;
    void reset() noexcept { cursor_ = 0; }
private:
    Kind kind_;
    std::vector<std::function<NodeStatus(float)>> children_;
    std::size_t cursor_{0};
};

} // namespace mo2::ai
