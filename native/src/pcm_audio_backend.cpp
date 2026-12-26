#include "mo2/audio/pcm_audio_backend.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
namespace mo2::audio {
std::size_t PcmAudioClip::frame_count() const noexcept {
    return channels == 0 ? 0 : samples.size() / channels;
}
bool PcmAudioClip::valid() const noexcept {
    if (sample_rate < 8000 || sample_rate > 384000 ||
        (channels != 1 && channels != 2) || samples.empty() ||
        samples.size() % channels != 0) return false;
    return std::all_of(samples.begin(), samples.end(),
                       [](float value) { return std::isfinite(value); });
}
bool PcmAudioBackend::register_clip(std::string asset, PcmAudioClip clip) {
    if (asset.empty() || !clip.valid()) return false;
    clips_.insert_or_assign(std::move(asset), std::move(clip));
    return true;
}
bool PcmAudioBackend::unregister_clip(const std::string& asset) noexcept {
    for (const auto& entry : voices_)
        if (entry.second.asset == asset) return false;
    return clips_.erase(asset) != 0;
}
bool PcmAudioBackend::has_clip(const std::string& asset) const noexcept {
    return clips_.contains(asset);
}
VoiceId PcmAudioBackend::play(const AudioSource& source,
                              const VoiceParameters& parameters) {
    if (!valid_source(source) || !clips_.contains(source.asset) ||
        next_id_ == 0 || !std::isfinite(parameters.gain) ||
        !std::isfinite(parameters.pitch) || parameters.pitch <= 0.0F ||
        !std::isfinite(parameters.pan) || !std::isfinite(parameters.low_pass_hz))
        return 0;
    const VoiceId id = next_id_++;
    voices_.emplace(id, Voice{source.asset, parameters});
    return id;
}
void PcmAudioBackend::stop(VoiceId id) noexcept { voices_.erase(id); }
void PcmAudioBackend::pause(VoiceId id, bool paused) noexcept {
    const auto it = voices_.find(id);
    if (it != voices_.end()) it->second.paused = paused;
}
void PcmAudioBackend::update(VoiceId id,
                             const VoiceParameters& parameters) noexcept {
    const auto it = voices_.find(id);
    if (it == voices_.end() || !std::isfinite(parameters.gain) ||
        !std::isfinite(parameters.pitch) || parameters.pitch <= 0.0F ||
        !std::isfinite(parameters.pan) || !std::isfinite(parameters.low_pass_hz))
        return;
    it->second.parameters = parameters;
}
std::size_t PcmAudioBackend::mix(float* output, std::size_t frames,
                                 std::uint32_t output_sample_rate,
                                 std::uint32_t output_channels) noexcept {
    if (!output || (output_channels != 1 && output_channels != 2) ||
        output_sample_rate < 8000 || output_sample_rate > 384000) return 0;
    std::fill(output, output + frames * output_channels, 0.0F);
    if (frames == 0) return 0;
    std::size_t contributing = 0;
    for (auto it = voices_.begin(); it != voices_.end();) {
        auto& voice = it->second;
        const auto clip_it = clips_.find(voice.asset);
        if (clip_it == clips_.end()) { it = voices_.erase(it); continue; }
        if (voice.paused) { ++it; continue; }
        const auto& clip = clip_it->second;
        const std::size_t source_frames = clip.frame_count();
        if (source_frames == 0) { it = voices_.erase(it); continue; }
        const auto& p = voice.parameters;
        const double step = static_cast<double>(clip.sample_rate) /
                            static_cast<double>(output_sample_rate) * p.pitch;
        const float pan = std::clamp(p.pan, -1.0F, 1.0F);
        const float left_pan = std::sqrt((1.0F - pan) * 0.5F);
        const float right_pan = std::sqrt((1.0F + pan) * 0.5F);
        const float gain = std::max(0.0F, p.gain);
        const float cutoff = std::clamp(p.low_pass_hz, 20.0F,
                                        static_cast<float>(output_sample_rate) * 0.5F);
        const float alpha = 1.0F - std::exp(-6.28318530718F * cutoff /
                                            static_cast<float>(output_sample_rate));
        bool contributed = false;
        bool finished = false;
        for (std::size_t frame = 0; frame < frames; ++frame) {
            if (voice.cursor >= static_cast<double>(source_frames)) {
                if (p.looping) voice.cursor = std::fmod(voice.cursor,
                                                        static_cast<double>(source_frames));
                else { finished = true; break; }
            }
            const auto index0 = static_cast<std::size_t>(voice.cursor);
            const auto index1 = std::min(index0 + 1, source_frames - 1);
            const float fraction = static_cast<float>(voice.cursor -
                                                       static_cast<double>(index0));
            const auto sample = [&](std::size_t index, std::uint32_t channel) {
                const auto source_channel = clip.channels == 1 ? 0U : channel;
                return clip.samples[index * clip.channels + source_channel];
            };
            const float raw_left = sample(index0, 0) +
                (sample(index1, 0) - sample(index0, 0)) * fraction;
            const float raw_right = clip.channels == 1 ? raw_left :
                sample(index0, 1) + (sample(index1, 1) - sample(index0, 1)) * fraction;
            voice.filter_left += alpha * (raw_left - voice.filter_left);
            voice.filter_right += alpha * (raw_right - voice.filter_right);
            const float left = voice.filter_left * gain * left_pan;
            const float right = voice.filter_right * gain * right_pan;
            if (output_channels == 1) output[frame] += (left + right) * 0.5F;
            else {
                output[frame * 2] += left;
                output[frame * 2 + 1] += right;
            }
            voice.cursor += step;
            contributed = true;
        }
        if (contributed) ++contributing;
        if (finished || (!p.looping && voice.cursor >=
                         static_cast<double>(source_frames))) it = voices_.erase(it);
        else ++it;
    }
    const std::size_t sample_count = frames * output_channels;
    for (std::size_t i = 0; i < sample_count; ++i)
        output[i] = std::clamp(output[i], -1.0F, 1.0F);
    return contributing;
}
} // namespace mo2::audio
