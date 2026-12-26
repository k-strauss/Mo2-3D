#pragma once
#include "mo2/audio/audio_engine.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
namespace mo2::audio {
struct PcmAudioClip {
    std::uint32_t sample_rate{48000};
    std::uint32_t channels{2};
    std::vector<float> samples;
    std::size_t frame_count() const noexcept;
    bool valid() const noexcept;
};
class PcmAudioBackend final : public AudioBackend {
public:
    bool register_clip(std::string asset, PcmAudioClip clip);
    bool unregister_clip(const std::string& asset) noexcept;
    bool has_clip(const std::string& asset) const noexcept;
    std::size_t clip_count() const noexcept { return clips_.size(); }
    VoiceId play(const AudioSource&, const VoiceParameters&) override;
    void stop(VoiceId) noexcept override;
    void pause(VoiceId, bool) noexcept override;
    void update(VoiceId, const VoiceParameters&) noexcept override;
    std::size_t mix(float* output, std::size_t frames,
                    std::uint32_t output_sample_rate,
                    std::uint32_t output_channels) noexcept;
    std::size_t active_voice_count() const noexcept { return voices_.size(); }
private:
    struct Voice {
        std::string asset;
        VoiceParameters parameters;
        double cursor{0.0};
        float filter_left{0.0F};
        float filter_right{0.0F};
        bool paused{false};
    };
    std::unordered_map<std::string, PcmAudioClip> clips_;
    std::unordered_map<VoiceId, Voice> voices_;
    VoiceId next_id_{1};
};
} // namespace mo2::audio
