#pragma once
#include "mo2/core/math.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace mo2::audio {
using VoiceId = std::uint64_t;
enum class Bus { Master, Music, Sfx, Voice, Ambient };
struct Listener { Vec3 position{}; Vec3 forward{0,0,-1}; Vec3 up{0,1,0}; };
struct SpatialSettings {
    bool enabled{false};
    float min_distance{1.0F};
    float max_distance{50.0F};
    float rolloff{1.0F};
    float spread{1.0F};
};
struct AudioSource {
    std::string asset;
    Bus bus{Bus::Sfx};
    float volume{1.0F};
    float pitch{1.0F};
    bool looping{false};
    bool autoplay{false};
    Vec3 position{};
    SpatialSettings spatial{};
};
struct BusState { float volume{1.0F}; bool muted{false}; float low_pass_hz{20000.0F}; float reverb_send{0.0F}; };
struct VoiceParameters { float gain{1.0F}; float pitch{1.0F}; float pan{0.0F}; float low_pass_hz{20000.0F}; float reverb_send{0.0F}; bool looping{false}; };
struct SpatialResult { float gain{1.0F}; float pan{0.0F}; };
bool valid_source(const AudioSource&) noexcept;
bool valid_bus_state(const BusState&) noexcept;
SpatialResult calculate_spatial(const Listener&, const AudioSource&) noexcept;

// The platform adapter owns decoding, device output, streaming and DSP implementation.
class AudioBackend {
public:
    virtual ~AudioBackend() = default;
    virtual VoiceId play(const AudioSource&, const VoiceParameters&) = 0;
    virtual void stop(VoiceId) noexcept = 0;
    virtual void pause(VoiceId, bool) noexcept = 0;
    virtual void update(VoiceId, const VoiceParameters&) noexcept = 0;
};
class AudioEngine {
public:
    explicit AudioEngine(AudioBackend* backend = nullptr) noexcept : backend_(backend) {}
    void set_backend(AudioBackend* backend) noexcept { backend_=backend; }
    void set_listener(const Listener& listener) noexcept { listener_=listener; }
    bool set_bus(Bus bus, const BusState& state) noexcept;
    const BusState& bus(Bus bus) const noexcept;
    VoiceId play(const AudioSource& source);
    bool stop(VoiceId id) noexcept;
    bool pause(VoiceId id, bool paused) noexcept;
    void update_source_position(VoiceId id, const Vec3& position) noexcept;
    void refresh_spatial_mix() noexcept;
    std::size_t active_voice_count() const noexcept { return voices_.size(); }
private:
    struct Voice { AudioSource source; VoiceParameters parameters; };
    VoiceParameters parameters_for(const AudioSource&) const noexcept;
    AudioBackend* backend_{nullptr};
    Listener listener_{};
    std::unordered_map<VoiceId, Voice> voices_;
    std::unordered_map<int, BusState> buses_;
    VoiceId next_id_{1};
};
} // namespace mo2::audio
