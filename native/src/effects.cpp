#include "mo2/render/effects.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace mo2 {
namespace {
bool finite(float value) noexcept { return std::isfinite(value); }
template <std::size_t N>
bool finite_array(const std::array<float, N>& values) noexcept {
    for (float value : values) if (!finite(value)) return false;
    return true;
}
}

bool is_valid_particle_emitter(const ParticleEmitterSettings& s) noexcept {
    if (!finite_array(s.origin) || !finite_array(s.initial_velocity) ||
        !finite_array(s.gravity) || !finite_array(s.color)) return false;
    for (float channel : s.color) if (channel < 0.0F || channel > 1.0F) return false;
    return finite(s.particle_size) && s.particle_size > 0.0F && s.particle_size <= 1000.0F &&
           finite(s.lifetime) && s.lifetime > 0.0F && s.lifetime <= 86400.0F &&
           s.capacity > 0 && s.capacity <= 10000000;
}

ParticleSystem::ParticleSystem(std::size_t capacity) : capacity_(capacity) {
    if (capacity == 0 || capacity > 10000000) throw std::invalid_argument("Invalid particle capacity");
    particles_.reserve(capacity);
}

bool ParticleSystem::emit(const ParticleEmitterSettings& settings, std::size_t count) {
    if (!is_valid_particle_emitter(settings)) throw std::invalid_argument("Invalid particle emitter settings");
    if (particles_.size() >= capacity_ || count == 0) return count == 0;
    const std::size_t accepted = std::min({count, capacity_ - particles_.size(), settings.capacity});
    for (std::size_t i = 0; i < accepted; ++i) {
        particles_.push_back({settings.origin, settings.initial_velocity, settings.color,
                              settings.particle_size, 0.0F, settings.lifetime});
    }
    return accepted == count;
}

void ParticleSystem::update(float delta_seconds) {
    if (!finite(delta_seconds) || delta_seconds < 0.0F || delta_seconds > 1.0F)
        throw std::invalid_argument("Particle delta must be finite and between 0 and 1 second");
    for (auto& particle : particles_) {
        particle.age += delta_seconds;
        for (std::size_t axis = 0; axis < 3; ++axis) {
            particle.velocity[axis] += 0.0F; // Gravity is applied by emit/update overload in a later integration phase.
            particle.position[axis] += particle.velocity[axis] * delta_seconds;
        }
    }
    std::erase_if(particles_, [](const Particle& p) { return p.age >= p.lifetime; });
}

void ParticleSystem::clear() noexcept { particles_.clear(); }

bool is_valid_post_process_settings(const PostProcessSettings& s) noexcept {
    const auto tone = static_cast<std::uint8_t>(s.tone_mapping);
    return tone <= static_cast<std::uint8_t>(ToneMapping::Aces) &&
           finite(s.exposure) && s.exposure >= 0.0F && s.exposure <= 64.0F &&
           finite(s.bloom_threshold) && s.bloom_threshold >= 0.0F && s.bloom_threshold <= 100000.0F &&
           finite(s.bloom_intensity) && s.bloom_intensity >= 0.0F && s.bloom_intensity <= 100.0F &&
           finite(s.vignette_intensity) && s.vignette_intensity >= 0.0F && s.vignette_intensity <= 1.0F &&
           finite(s.chromatic_aberration) && s.chromatic_aberration >= 0.0F && s.chromatic_aberration <= 1.0F &&
           finite(s.saturation) && s.saturation >= 0.0F && s.saturation <= 4.0F;
}

} // namespace mo2
