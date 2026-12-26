#include "mo2/editor/audio_document.hpp"

#include <cassert>
#include <limits>

using namespace mo2;
using namespace mo2::editor;

int main() {
    AudioDocument doc;
    assert(doc.tracks().empty());
    assert(doc.buses().size() == 5);
    assert(doc.find_bus(audio::Bus::Master) != nullptr);
    assert(doc.find_bus(audio::Bus::Music) != nullptr);

    audio::AudioSource music;
    music.asset = "audio/music/theme.ogg";
    music.bus = audio::Bus::Music;
    music.volume = 0.8F;
    music.looping = true;
    const auto track = doc.add_track("Main Theme", music, 2.0F, 30.0F);
    assert(track != 0 && doc.find_track(track));
    assert(doc.find_track(track)->timeline_start == 2.0F);
    assert(doc.select_track(track) && doc.selected_track() == track);

    assert(doc.rename_track(track, "Level Music"));
    assert(doc.set_track_timing(track, 4.0F, 45.0F));
    assert(doc.set_track_mute(track, true));
    assert(doc.set_track_solo(track, true));
    assert(doc.find_track(track)->muted && doc.find_track(track)->solo);

    audio::AudioSource changed = music;
    changed.volume = 0.4F;
    assert(doc.set_track_source(track, changed));
    audio::BusState bus;
    bus.volume = 0.65F;
    bus.low_pass_hz = 12000.0F;
    bus.reverb_send = 0.2F;
    assert(doc.set_bus_state(audio::Bus::Music, bus));
    assert(doc.find_bus(audio::Bus::Music)->state.volume == 0.65F);

    const auto revision = doc.revision();
    assert(!doc.set_track_timing(track, -1.0F, 1.0F));
    assert(!doc.set_track_timing(track, 0.0F, 0.0F));
    assert(!doc.set_bus_state(audio::Bus::Sfx, audio::BusState{-1.0F, false, 20000.0F, 0.0F}));
    audio::AudioSource invalid;
    assert(doc.add_track("Broken", invalid) == 0);
    assert(doc.revision() == revision);

    doc.mark_saved();
    assert(!doc.modified());
    const auto second = doc.add_track("Explosion", audio::AudioSource{.asset="audio/sfx/explosion.wav"});
    assert(second > track && doc.modified());
    assert(doc.remove_track(track));
    assert(doc.selected_track() == 0);
    assert(!doc.remove_track(track));
    doc.clear_selection();
    assert(doc.selected_track() == 0);
    return 0;
}
