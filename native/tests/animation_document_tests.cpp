#include "mo2/editor/animation_document.hpp"

#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

using namespace mo2;
using namespace mo2::editor;

int main() {
    Skeleton skeleton;
    skeleton.bones.push_back(Bone{"root", -1, {}, {}, {1.0F, 1.0F, 1.0F}, Mat4::identity()});
    skeleton.bones.push_back(Bone{"hand", 0, {0.0F, 1.0F, 0.0F}, {}, {1.0F, 1.0F, 1.0F}, Mat4::identity()});

    AnimationClip idle;
    idle.name = "Idle";
    idle.duration_ticks = 60.0;
    idle.ticks_per_second = 30.0;
    idle.looping = true;

    AnimationDocument document;
    assert(document.set_model(skeleton, {idle}));
    assert(document.selected_clip_name() == "Idle");
    assert(!document.modified());
    assert(document.select_clip("Idle"));
    assert(!document.select_clip("Missing"));

    assert(document.set_translation_key("Idle", 1, 10.0, {1.0F, 2.0F, 3.0F}));
    assert(document.set_translation_key("Idle", 1, 0.0, {0.0F, 1.0F, 0.0F}));
    assert(document.set_translation_key("Idle", 1, 10.0, {2.0F, 3.0F, 4.0F}));
    assert(document.set_rotation_key("Idle", 1, 5.0, {0.0F, 0.0F, 0.0F, 2.0F}));
    assert(document.set_scale_key("Idle", 1, 5.0, {1.2F, 1.2F, 1.2F}));

    const auto* clip = document.selected_clip();
    assert(clip && clip->tracks.size() == 1);
    assert(clip->tracks[0].translations.size() == 2);
    assert(clip->tracks[0].translations[0].time == 0.0);
    assert(clip->tracks[0].translations[1].value.x == 2.0F);
    assert(std::abs(clip->tracks[0].rotations[0].value.length() - 1.0F) < 1.0e-5F);

    const auto before_invalid = document.revision();
    assert(!document.set_translation_key("Idle", 99, 0.0, {}));
    assert(!document.set_translation_key("Idle", 1, -1.0, {}));
    assert(!document.set_translation_key("Idle", 1, 2.0,
        {std::numeric_limits<float>::quiet_NaN(), 0.0F, 0.0F}));
    assert(document.revision() == before_invalid);

    assert(document.remove_key("Idle", 1, 0, AnimationKeyKind::Translation));
    assert(!document.remove_key("Idle", 1, 99, AnimationKeyKind::Translation));
    assert(document.set_clip_timing("Idle", 120.0, 60.0));
    assert(document.set_clip_looping("Idle", false));
    assert(!document.set_clip_timing("Idle", -1.0, 30.0));

    AnimationClip run;
    run.name = "Run";
    run.duration_ticks = 30.0;
    assert(document.add_clip(run));
    assert(!document.add_clip(run));
    assert(document.rename_clip("Run", "RunFast"));
    assert(!document.rename_clip("RunFast", "Idle"));
    assert(document.select_clip("RunFast"));
    assert(document.erase_clip("RunFast"));
    assert(document.selected_clip_name() == "Idle");

    document.mark_saved();
    assert(!document.modified());
    assert(document.revision() > 0);
    assert(!document.erase_clip("Unknown"));
    return 0;
}
