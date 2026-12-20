#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mo2 {

struct Particle {
    std::array<float, 3> position{};
    std::array<float, 3> velocity{};
    std::array<float, 3> gravity{0.0F, -9.81F, 0.0F};
    std::array<float, 4> color{1.0F, 1.0F, 1.0F, 1.0F};
    float size{1.0F};
    float age{0.0F};
    float lifetime{1.0F};
};

struct ParticleEmitterSettings {
    std::array<float, 3> origin{};
    std::array<float, 3> initial_velocity{};
    std::array<float, 3> gravity{0.0F, -9.81F, 0.0F};
    std::array<float, 4> color{1.0F, 1.0F, 1.0F, 1.0F};
    float particle_size{1.0F};
    float lifetime{1.0F};
    std::size_t capacity{1024};
};

bool is_valid_particle_emitter(const ParticleEmitterSettings& settings) noexcept;

class ParticleSystem {
public:
    explicit ParticleSystem(std::size_t capacity = 1024);
    bool emit(const ParticleEmitterSettings& settings, std::size_t count = 1);
    void update(float delta_seconds);
    void clear() noexcept;
    std::size_t size() const noexcept { return particles_.size(); }
    std::size_t capacity() const noexcept { return capacity_; }
    const std::vector<Particle>& particles() const noexcept { return particles_; }

private:
    std::size_t capacity_;
    std::vector<Particle> particles_;
};

enum class ToneMapping : std::uint8_t { None, Reinhard, Aces };

struct PostProcessSettings {
    ToneMapping tone_mapping{ToneMapping::Aces};
    float exposure{1.0F};
    bool bloom_enabled{false};
    float bloom_threshold{1.0F};
    float bloom_intensity{0.05F};
    bool vignette_enabled{false};
    float vignette_intensity{0.25F};
    float chromatic_aberration{0.0F};
    float saturation{1.0F};
};

bool is_valid_post_process_settings(const PostProcessSettings& settings) noexcept;

} // namespace mo2
