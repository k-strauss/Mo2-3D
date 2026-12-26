#include "mo2/audio/pcm_audio_backend.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>
int main() {
    using namespace mo2::audio;
    PcmAudioBackend backend;
    PcmAudioClip clip;
    clip.sample_rate = 48000;
    clip.channels = 1;
    clip.samples = {0.5F, 0.5F, -0.5F, -0.5F};
    assert(clip.valid() && clip.frame_count() == 4);
    assert(backend.register_clip("tone", clip));
    assert(backend.has_clip("tone"));
    assert(!backend.register_clip("bad", PcmAudioClip{}));
    AudioSource source;
    source.asset = "tone";
    VoiceParameters parameters;
    const VoiceId id = backend.play(source, parameters);
    assert(id != 0 && backend.active_voice_count() == 1);
    std::vector<float> output(8, 99.0F);
    assert(backend.mix(output.data(), 4, 48000, 2) == 1);
    assert(output[0] > 0.0F && output[1] > 0.0F);
    assert(output[4] < 0.0F && output[5] < 0.0F);
    assert(backend.active_voice_count() == 0);
    const VoiceId paused = backend.play(source, parameters);
    backend.pause(paused, true);
    std::fill(output.begin(), output.end(), 7.0F);
    assert(backend.mix(output.data(), 4, 48000, 2) == 0);
    for (float sample : output) assert(sample == 0.0F);
    assert(backend.active_voice_count() == 1);
    backend.stop(paused);
    assert(backend.active_voice_count() == 0);
    parameters.pan = 1.0F;
    const VoiceId right = backend.play(source, parameters);
    assert(right != 0);
    output.assign(2, 0.0F);
    assert(backend.mix(output.data(), 1, 48000, 2) == 1);
    assert(std::fabs(output[1]) > std::fabs(output[0]));
    backend.stop(right);
    assert(backend.unregister_clip("tone"));
    assert(!backend.has_clip("tone"));
    return 0;
}
