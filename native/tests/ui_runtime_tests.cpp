#include "mo2/ui/ui_runtime.hpp"

#include <cassert>
#include <cmath>

int main() {
    mo2::editor::UiDocument document;
    const auto panel = document.create_element(document.root_id(),
        mo2::editor::UiWidgetKind::Panel, "HUD");
    const auto button = document.create_element(panel,
        mo2::editor::UiWidgetKind::Button, "Start", "Jouer");
    assert(panel != 0 && button != 0);
    assert(document.set_rect(panel, {100.0F, 80.0F, 500.0F, 300.0F}));
    assert(document.set_rect(button, {20.0F, 30.0F, 120.0F, 48.0F}));

    mo2::ui::UiRuntime runtime;
    const auto& frame = runtime.build_frame(document, {960.0F, 540.0F});
    assert(frame.commands.size() == 2);
    assert(std::abs(frame.commands.back().bounds.x - 60.0F) < 0.001F);
    assert(std::abs(frame.commands.back().bounds.y - 55.0F) < 0.001F);
    assert(runtime.hit_test(70.0F, 65.0F) == button);
    assert(runtime.pointer_down(70.0F, 65.0F));
    const auto click = runtime.pointer_up(70.0F, 65.0F);
    assert(click && click->target == button);

    assert(runtime.pointer_down(70.0F, 65.0F));
    assert(!runtime.pointer_up(400.0F, 400.0F));
    assert(document.set_enabled(panel, false));
    runtime.build_frame(document, {960.0F, 540.0F});
    assert(runtime.hit_test(70.0F, 65.0F) == 0);

    assert(document.set_enabled(panel, true));
    assert(document.set_layout(panel, mo2::editor::UiLayoutMode::Vertical, 10.0F));
    runtime.build_frame(document, {960.0F, 540.0F});
    assert(std::abs(runtime.frame().commands.back().bounds.y - 40.0F) < 0.001F);

    runtime.build_frame(document, {0.0F, 540.0F});
    assert(runtime.frame().commands.empty());
    return 0;
}
