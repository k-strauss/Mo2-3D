#include "mo2/ui/ui_runtime.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

namespace mo2::ui {
namespace {
float anchor_offset(editor::UiAnchor anchor, bool horizontal, float extent) noexcept {
    if (horizontal) {
        if (anchor == editor::UiAnchor::Top || anchor == editor::UiAnchor::Center ||
            anchor == editor::UiAnchor::Bottom) return extent * 0.5F;
        if (anchor == editor::UiAnchor::TopRight || anchor == editor::UiAnchor::Right ||
            anchor == editor::UiAnchor::BottomRight) return extent;
        return 0.0F;
    }
    if (anchor == editor::UiAnchor::Left || anchor == editor::UiAnchor::Center ||
        anchor == editor::UiAnchor::Right) return extent * 0.5F;
    if (anchor == editor::UiAnchor::BottomLeft || anchor == editor::UiAnchor::Bottom ||
        anchor == editor::UiAnchor::BottomRight) return extent;
    return 0.0F;
}

bool contains(const Rect& r, float x, float y) noexcept {
    return x >= r.x && y >= r.y && x <= r.x + r.width && y <= r.y + r.height;
}
}

Frame UiRuntime::build_frame(const editor::UiDocument& document, Viewport viewport) const {
    Frame result;
    if (!std::isfinite(viewport.width) || !std::isfinite(viewport.height) ||
        viewport.width <= 0.0F || viewport.height <= 0.0F) {
        frame_ = {};
        hovered_ = pressed_ = 0;
        return frame_;
    }
    const auto* root = document.find(document.root_id());
    if (!root || root->rect.width <= 0.0F || root->rect.height <= 0.0F) {
        frame_ = {};
        hovered_ = pressed_ = 0;
        return frame_;
    }
    result.scale_x = viewport.width / root->rect.width;
    result.scale_y = viewport.height / root->rect.height;
    const auto root_bounds = Rect{0.0F, 0.0F, root->rect.width, root->rect.height};

    std::function<void(editor::UiElementId, Rect, bool, std::size_t)> visit;
    visit = [&](editor::UiElementId parent_id, Rect parent_bounds, bool inherited_enabled,
                std::size_t depth) {
        if (depth > document.elements().size()) return;
        const auto* parent = document.find(parent_id);
        if (!parent || !parent->visible) return;
        const bool parent_enabled = inherited_enabled && parent->enabled;
        const auto child_ids = document.children(parent_id);
        float cursor = 0.0F;
        const auto mode = document.layout(parent_id);
        const float spacing = document.spacing(parent_id);
        for (const auto id : child_ids) {
            const auto* element = document.find(id);
            if (!element || !element->visible) continue;
            float x = parent_bounds.x + element->rect.x;
            float y = parent_bounds.y + element->rect.y;
            if (mode == editor::UiLayoutMode::Horizontal) {
                x = parent_bounds.x + cursor;
                cursor += element->rect.width + spacing;
            } else if (mode == editor::UiLayoutMode::Vertical) {
                y = parent_bounds.y + cursor;
                cursor += element->rect.height + spacing;
            } else {
                x = parent_bounds.x + anchor_offset(element->anchor, true, parent_bounds.width)
                    + element->rect.x - anchor_offset(element->anchor, true, element->rect.width);
                y = parent_bounds.y + anchor_offset(element->anchor, false, parent_bounds.height)
                    + element->rect.y - anchor_offset(element->anchor, false, element->rect.height);
            }
            const Rect bounds{x, y, element->rect.width, element->rect.height};
            const bool enabled = parent_enabled && element->enabled;
            result.commands.push_back({id, element->kind,
                {bounds.x * result.scale_x, bounds.y * result.scale_y,
                 bounds.width * result.scale_x, bounds.height * result.scale_y},
                element->color, element->text, enabled});
            visit(id, bounds, enabled, depth + 1);
        }
    };
    if (root->visible) visit(root->id, root_bounds, true, 0);
    frame_ = std::move(result);
    hovered_ = hit_test(hovered_ ? 0.0F : -1.0F, -1.0F);
    pressed_ = 0;
    return frame_;
}

editor::UiElementId UiRuntime::hit_test(float x, float y) const noexcept {
    if (!std::isfinite(x) || !std::isfinite(y)) return 0;
    for (auto it = frame_.commands.rbegin(); it != frame_.commands.rend(); ++it) {
        if (it->kind == editor::UiWidgetKind::Button && it->enabled &&
            contains(it->bounds, x, y)) return it->id;
    }
    return 0;
}
editor::UiElementId UiRuntime::hovered() const noexcept { return hovered_; }
void UiRuntime::pointer_move(float x, float y) noexcept { hovered_ = hit_test(x, y); }
bool UiRuntime::pointer_down(float x, float y) noexcept {
    pressed_ = hit_test(x, y);
    return pressed_ != 0;
}
std::optional<UiEvent> UiRuntime::pointer_up(float x, float y) noexcept {
    const auto released = hit_test(x, y);
    const auto target = pressed_;
    pressed_ = 0;
    if (target != 0 && target == released) {
        hovered_ = released;
        return UiEvent{EventType::Click, target};
    }
    hovered_ = released;
    return std::nullopt;
}
void UiRuntime::cancel_pointer() noexcept { pressed_ = 0; hovered_ = 0; }
const Frame& UiRuntime::frame() const noexcept { return frame_; }

} // namespace mo2::ui
