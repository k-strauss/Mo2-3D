#include "mo2/editor/audio_document.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace mo2::editor {
namespace {
bool valid_bus(mo2::audio::Bus bus) noexcept {
    return bus >= mo2::audio::Bus::Master && bus <= mo2::audio::Bus::Ambient;
}
bool valid_timing(float start, float duration) noexcept {
    return std::isfinite(start) && std::isfinite(duration) && start >= 0.0F && duration > 0.0F;
}
const char* bus_name(mo2::audio::Bus bus) noexcept {
    switch (bus) {
        case mo2::audio::Bus::Master: return "Master";
        case mo2::audio::Bus::Music: return "Music";
        case mo2::audio::Bus::Sfx: return "SFX";
        case mo2::audio::Bus::Voice: return "Voice";
        case mo2::audio::Bus::Ambient: return "Ambient";
    }
    return "Unknown";
}
}

AudioDocument::AudioDocument() {
    for (const auto bus : {mo2::audio::Bus::Master, mo2::audio::Bus::Music,
                           mo2::audio::Bus::Sfx, mo2::audio::Bus::Voice,
                           mo2::audio::Bus::Ambient}) {
        buses_.push_back({bus, bus_name(bus), {}});
    }
}
const std::vector<AudioTrack>& AudioDocument::tracks() const noexcept { return tracks_; }
const std::vector<AudioBusDocument>& AudioDocument::buses() const noexcept { return buses_; }
const AudioTrack* AudioDocument::find_track(AudioTrackId id) const noexcept {
    const auto it = std::find_if(tracks_.begin(), tracks_.end(),
        [id](const AudioTrack& track) { return track.id == id; });
    return it == tracks_.end() ? nullptr : &*it;
}
AudioTrack* AudioDocument::find_track_mutable(AudioTrackId id) noexcept {
    auto it = std::find_if(tracks_.begin(), tracks_.end(),
        [id](const AudioTrack& track) { return track.id == id; });
    return it == tracks_.end() ? nullptr : &*it;
}
AudioTrackId AudioDocument::add_track(std::string name, mo2::audio::AudioSource source,
                                      float start, float duration) {
    if (name.empty() || !mo2::audio::valid_source(source) || !valid_timing(start, duration) ||
        next_id_ == 0 || next_id_ == std::numeric_limits<AudioTrackId>::max()) return 0;
    const auto id = next_id_++;
    tracks_.push_back({id, std::move(name), std::move(source), false, false, start, duration});
    touch();
    return id;
}
bool AudioDocument::remove_track(AudioTrackId id) {
    const auto it = std::find_if(tracks_.begin(), tracks_.end(),
        [id](const AudioTrack& track) { return track.id == id; });
    if (it == tracks_.end()) return false;
    tracks_.erase(it);
    if (selected_ == id) selected_ = 0;
    touch();
    return true;
}
bool AudioDocument::rename_track(AudioTrackId id, std::string name) {
    auto* track = find_track_mutable(id);
    if (!track || name.empty()) return false;
    if (track->name == name) return true;
    track->name = std::move(name); touch(); return true;
}
bool AudioDocument::set_track_source(AudioTrackId id, mo2::audio::AudioSource source) {
    auto* track = find_track_mutable(id);
    if (!track || !mo2::audio::valid_source(source)) return false;
    track->source = std::move(source); touch(); return true;
}
bool AudioDocument::set_track_timing(AudioTrackId id, float start, float duration) {
    auto* track = find_track_mutable(id);
    if (!track || !valid_timing(start, duration)) return false;
    if (track->timeline_start == start && track->timeline_duration == duration) return true;
    track->timeline_start = start; track->timeline_duration = duration; touch(); return true;
}
bool AudioDocument::set_track_mute(AudioTrackId id, bool muted) {
    auto* track = find_track_mutable(id);
    if (!track || track->muted == muted) return track != nullptr;
    track->muted = muted; touch(); return true;
}
bool AudioDocument::set_track_solo(AudioTrackId id, bool solo) {
    auto* track = find_track_mutable(id);
    if (!track || track->solo == solo) return track != nullptr;
    track->solo = solo; touch(); return true;
}
bool AudioDocument::set_bus_state(mo2::audio::Bus bus, mo2::audio::BusState state) {
    if (!valid_bus(bus) || !mo2::audio::valid_bus_state(state)) return false;
    auto it = std::find_if(buses_.begin(), buses_.end(),
        [bus](const AudioBusDocument& entry) { return entry.bus == bus; });
    if (it == buses_.end()) return false;
    it->state = state; touch(); return true;
}
const AudioBusDocument* AudioDocument::find_bus(mo2::audio::Bus bus) const noexcept {
    const auto it = std::find_if(buses_.begin(), buses_.end(),
        [bus](const AudioBusDocument& entry) { return entry.bus == bus; });
    return it == buses_.end() ? nullptr : &*it;
}
bool AudioDocument::select_track(AudioTrackId id) noexcept {
    if (!find_track(id)) return false;
    selected_ = id; return true;
}
void AudioDocument::clear_selection() noexcept { selected_ = 0; }
AudioTrackId AudioDocument::selected_track() const noexcept { return selected_; }
bool AudioDocument::modified() const noexcept { return modified_; }
std::uint64_t AudioDocument::revision() const noexcept { return revision_; }
void AudioDocument::mark_saved() noexcept { modified_ = false; }
void AudioDocument::touch() noexcept {
    modified_ = true;
    if (revision_ != std::numeric_limits<std::uint64_t>::max()) ++revision_;
}
} // namespace mo2::editor
