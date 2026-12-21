#pragma once

#include "mo2/core/math.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace mo2 {

struct VehicleSettings {
    float mass{1200.0F};
    float engine_force{8000.0F};
    float brake_force{12000.0F};
    float maximum_speed{70.0F};
    float steering_angle_degrees{32.0F};
    float wheel_base{2.6F};
    float drag{0.015F};
    float rolling_resistance{0.02F};
};

struct VehicleInput {
    float throttle{0.0F}; // -1 reverse, +1 forward
    float brake{0.0F};    // 0..1
    float steering{0.0F}; // -1..1
};

struct VehicleState {
    Vec3 position{};
    float heading_radians{0.0F};
    float forward_speed{0.0F};
    Vec3 velocity{};
};

bool is_valid_vehicle_settings(const VehicleSettings& settings,
                               std::string* error = nullptr) noexcept;
bool is_valid_vehicle_input(const VehicleInput& input) noexcept;
bool update_vehicle(VehicleState& state, const VehicleSettings& settings,
                    const VehicleInput& input, float delta_time) noexcept;

struct ClothSettings {
    std::size_t columns{16};
    std::size_t rows{16};
    float spacing{0.1F};
    float particle_mass{0.1F};
    float damping{0.01F};
    unsigned int solver_iterations{5};
    Vec3 gravity{0.0F, -9.81F, 0.0F};
};

struct ClothParticle {
    Vec3 position{};
    Vec3 previous_position{};
    bool pinned{false};
};

struct ClothConstraint {
    std::size_t particle_a{0};
    std::size_t particle_b{0};
    float rest_length{0.0F};
};

class ClothSimulation {
public:
    bool initialize(const ClothSettings& settings, const Vec3& origin,
                    std::string* error = nullptr);
    bool pin(std::size_t column, std::size_t row, bool pinned = true) noexcept;
    bool set_particle_position(std::size_t column, std::size_t row,
                               const Vec3& position) noexcept;
    bool update(float delta_time) noexcept;
    void reset() noexcept;

    const ClothSettings& settings() const noexcept { return settings_; }
    const std::vector<ClothParticle>& particles() const noexcept { return particles_; }
    const std::vector<ClothConstraint>& constraints() const noexcept { return constraints_; }
    std::size_t particle_count() const noexcept { return particles_.size(); }
    std::size_t constraint_count() const noexcept { return constraints_.size(); }
    const ClothParticle* particle(std::size_t column, std::size_t row) const noexcept;

private:
    std::size_t index(std::size_t column, std::size_t row) const noexcept;
    ClothSettings settings_{};
    std::vector<ClothParticle> particles_;
    std::vector<ClothConstraint> constraints_;
    std::vector<ClothParticle> initial_particles_;
};

} // namespace mo2
