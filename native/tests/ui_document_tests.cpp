#include "mo2/editor/ui_document.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using namespace mo2::editor;

int main() {
    UiDocument doc;
    assert(doc.root_id() == 1);
    assert(doc.find(1) && doc.find(1)->name == "Canvas");
    assert(doc.layout(1) == UiLayoutMode::Absolute);

    const auto panel = doc.create_element(1, UiWidgetKind::Panel, "HUD");
    const auto label = doc.create_element(panel, UiWidgetKind::Label, "Score", "Score: 0");
    const auto button = doc.create_element(panel, UiWidgetKind::Button, "Play", "Play");
    assert(panel != 0 && label != 0 && button != 0);
    assert(doc.children(1).size() == 1);
    assert(doc.children(panel).size() == 2);

    assert(doc.set_rect(label, {12.0F, 18.0F, 240.0F, 48.0F}));
    assert(doc.set_text(label, "Score: 10"));
    assert(doc.set_name(label, "ScoreLabel"));
    assert(doc.set_color(label, {0.2F, 0.4F, 0.8F, 1.0F}));
    assert(doc.set_anchor(label, UiAnchor::TopLeft));
    assert(doc.set_visible(button, false));
    assert(doc.set_enabled(button, false));
    assert(doc.set_layout(panel, UiLayoutMode::Vertical, 8.0F));
    assert(doc.layout(panel) == UiLayoutMode::Vertical);
    assert(doc.spacing(panel) == 8.0F);
    assert(doc.select(label) && doc.selected() == label);

    const auto revision = doc.revision();
    assert(!doc.set_rect(label, {0.0F, 0.0F, -1.0F, 10.0F}));
    assert(!doc.set_color(label, {2.0F, 0.0F, 0.0F, 1.0F}));
    assert(!doc.set_anchor(label, static_cast<UiAnchor>(255)));
    assert(!doc.set_layout(panel, UiLayoutMode::Vertical,
                           std::numeric_limits<float>::quiet_NaN()));
    assert(doc.revision() == revision);

    assert(!doc.reparent(panel, label));
    assert(doc.reparent(button, 1));
    assert(doc.find(button)->parent == 1);
    assert(doc.reparent(button, panel));
    assert(doc.remove_element(panel));
    assert(!doc.find(panel) && !doc.find(label) && !doc.find(button));
    assert(doc.selected() == 0);
    assert(!doc.remove_element(1));
    assert(!doc.reparent(1, panel));

    doc.mark_saved();
    assert(!doc.modified());
    const auto next = doc.create_element(1, UiWidgetKind::Image, "Logo");
    assert(next > button && doc.modified());
    doc.clear_selection();
    assert(doc.selected() == 0);
    return 0;
}
