#pragma once

#include "mo2/audio/audio_engine.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace mo2::editor {

using AudioTrackId = std::uint64_t;

struct AudioTrack {
    AudioTrackId id{0};
    std::string name;
    mo2::audio::AudioSource source;
    bool muted{false};
    bool solo{false};
    float timeline_start{0.0F};
    float timeline_duration{1.0F};
};

struct AudioBusDocument {
    mo2::audio::Bus bus{mo2::audio::Bus::Sfx};
    std::string name;
    mo2::audio::BusState state{};
};

class AudioDocument {
public:
    AudioDocument();

    const std::vector<AudioTrack>& tracks() const noexcept;
    const std::vector<AudioBusDocument>& buses() const noexcept;
    const AudioTrack* find_track(AudioTrackId id) const noexcept;
    AudioTrackId add_track(std::string name, mo2::audio::AudioSource source,
                           float timeline_start = 0.0F, float timeline_duration = 1.0F);
    bool remove_track(AudioTrackId id);
    bool rename_track(AudioTrackId id, std::string name);
    bool set_track_source(AudioTrackId id, mo2::audio::AudioSource source);
    bool set_track_timing(AudioTrackId id, float start, float duration);
    bool set_track_mute(AudioTrackId id, bool muted);
    bool set_track_solo(AudioTrackId id, bool solo);
    bool set_bus_state(mo2::audio::Bus bus, mo2::audio::BusState state);
    const AudioBusDocument* find_bus(mo2::audio::Bus bus) const noexcept;

    bool select_track(AudioTrackId id) noexcept;
    void clear_selection() noexcept;
    AudioTrackId selected_track() const noexcept;
    bool modified() const noexcept;
    std::uint64_t revision() const noexcept;
    void mark_saved() noexcept;

private:
    AudioTrack* find_track_mutable(AudioTrackId id) noexcept;
    void touch() noexcept;

    std::vector<AudioTrack> tracks_;
    std::vector<AudioBusDocument> buses_;
    AudioTrackId next_id_{1};
    AudioTrackId selected_{0};
    bool modified_{false};
    std::uint64_t revision_{0};
};

} // namespace mo2::editor
