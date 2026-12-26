#include "mo2/editor/ui_document.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace mo2::editor {
namespace {
bool valid_rect(const UiRect& r) noexcept {
    return std::isfinite(r.x) && std::isfinite(r.y) &&
           std::isfinite(r.width) && std::isfinite(r.height) &&
           r.width >= 0.0F && r.height >= 0.0F;
}
bool valid_color(const UiColor& c) noexcept {
    const auto channel = [](float v) { return std::isfinite(v) && v >= 0.0F && v <= 1.0F; };
    return channel(c.r) && channel(c.g) && channel(c.b) && channel(c.a);
}
bool valid_kind(UiWidgetKind v) noexcept {
    return v >= UiWidgetKind::Panel && v <= UiWidgetKind::ProgressBar;
}
bool valid_anchor(UiAnchor v) noexcept {
    return v >= UiAnchor::TopLeft && v <= UiAnchor::BottomRight;
}
}

UiDocument::UiDocument() {
    UiElement root;
    root.id = 1;
    root.name = "Canvas";
    root.kind = UiWidgetKind::Panel;
    root.rect = {0.0F, 0.0F, 1920.0F, 1080.0F};
    elements_.push_back(std::move(root));
    layouts_.push_back({1, UiLayoutMode::Absolute, 0.0F});
}

UiElementId UiDocument::root_id() const noexcept { return 1; }
const UiElement* UiDocument::find(UiElementId id) const noexcept {
    const auto it = std::find_if(elements_.begin(), elements_.end(),
        [id](const UiElement& e) { return e.id == id; });
    return it == elements_.end() ? nullptr : &*it;
}
UiElement* UiDocument::find_mutable(UiElementId id) noexcept {
    auto it = std::find_if(elements_.begin(), elements_.end(),
        [id](const UiElement& e) { return e.id == id; });
    return it == elements_.end() ? nullptr : &*it;
}
const std::vector<UiElement>& UiDocument::elements() const noexcept { return elements_; }
std::vector<UiElementId> UiDocument::children(UiElementId parent) const {
    std::vector<UiElementId> result;
    for (const auto& element : elements_) if (element.parent == parent) result.push_back(element.id);
    return result;
}
UiElementId UiDocument::create_element(UiElementId parent, UiWidgetKind kind,
                                       std::string name, std::string text) {
    if (!find(parent) || !valid_kind(kind) || name.empty() ||
        next_id_ == 0 || next_id_ == std::numeric_limits<UiElementId>::max()) return 0;
    UiElement element;
    element.id = next_id_++;
    element.parent = parent;
    element.kind = kind;
    element.name = std::move(name);
    element.text = std::move(text);
    elements_.push_back(std::move(element));
    touch();
    return elements_.back().id;
}
bool UiDocument::is_descendant(UiElementId candidate, UiElementId ancestor) const noexcept {
    const UiElement* current = find(candidate);
    std::size_t guard = 0;
    while (current && current->parent != 0 && guard++ <= elements_.size()) {
        if (current->parent == ancestor) return true;
        current = find(current->parent);
    }
    return false;
}
bool UiDocument::remove_element(UiElementId id) {
    if (id == root_id() || !find(id)) return false;
    std::vector<UiElementId> doomed{id};
    for (std::size_t i = 0; i < doomed.size(); ++i)
        for (const auto child : children(doomed[i])) doomed.push_back(child);
    elements_.erase(std::remove_if(elements_.begin(), elements_.end(), [&](const UiElement& e) {
        return std::find(doomed.begin(), doomed.end(), e.id) != doomed.end();
    }), elements_.end());
    layouts_.erase(std::remove_if(layouts_.begin(), layouts_.end(), [&](const LayoutState& l) {
        return std::find(doomed.begin(), doomed.end(), l.id) != doomed.end();
    }), layouts_.end());
    if (std::find(doomed.begin(), doomed.end(), selected_) != doomed.end()) selected_ = 0;
    touch();
    return true;
}
bool UiDocument::reparent(UiElementId id, UiElementId new_parent) {
    auto* element = find_mutable(id);
    if (!element || id == root_id() || !find(new_parent) ||
        id == new_parent || is_descendant(new_parent, id)) return false;
    if (element->parent == new_parent) return true;
    element->parent = new_parent;
    touch();
    return true;
}
bool UiDocument::set_rect(UiElementId id, UiRect rect) {
    auto* e = find_mutable(id);
    if (!e || !valid_rect(rect)) return false;
    if (e->rect.x == rect.x && e->rect.y == rect.y &&
        e->rect.width == rect.width && e->rect.height == rect.height) return true;
    e->rect = rect; touch(); return true;
}
bool UiDocument::set_text(UiElementId id, std::string text) {
    auto* e = find_mutable(id); if (!e || e->text == text) return e != nullptr;
    e->text = std::move(text); touch(); return true;
}
bool UiDocument::set_name(UiElementId id, std::string name) {
    auto* e = find_mutable(id); if (!e || name.empty()) return false;
    if (e->name == name) return true;
    e->name = std::move(name); touch(); return true;
}
bool UiDocument::set_color(UiElementId id, UiColor color) {
    auto* e = find_mutable(id); if (!e || !valid_color(color)) return false;
    e->color = color; touch(); return true;
}
bool UiDocument::set_anchor(UiElementId id, UiAnchor anchor) {
    auto* e = find_mutable(id); if (!e || !valid_anchor(anchor)) return false;
    if (e->anchor == anchor) return true;
    e->anchor = anchor; touch(); return true;
}
bool UiDocument::set_visible(UiElementId id, bool visible) {
    auto* e = find_mutable(id); if (!e || e->visible == visible) return e != nullptr;
    e->visible = visible; touch(); return true;
}
bool UiDocument::set_enabled(UiElementId id, bool enabled) {
    auto* e = find_mutable(id); if (!e || e->enabled == enabled) return e != nullptr;
    e->enabled = enabled; touch(); return true;
}
bool UiDocument::set_layout(UiElementId id, UiLayoutMode mode, float spacing_value) {
    if (!find(id) || mode < UiLayoutMode::Absolute || mode > UiLayoutMode::Vertical ||
        !std::isfinite(spacing_value) || spacing_value < 0.0F) return false;
    auto it = std::find_if(layouts_.begin(), layouts_.end(),
        [id](const LayoutState& s) { return s.id == id; });
    if (it == layouts_.end()) layouts_.push_back({id, mode, spacing_value});
    else { if (it->mode == mode && it->spacing == spacing_value) return true;
           it->mode = mode; it->spacing = spacing_value; }
    touch(); return true;
}
UiLayoutMode UiDocument::layout(UiElementId id) const noexcept {
    const auto it = std::find_if(layouts_.begin(), layouts_.end(),
        [id](const LayoutState& s) { return s.id == id; });
    return it == layouts_.end() ? UiLayoutMode::Absolute : it->mode;
}
float UiDocument::spacing(UiElementId id) const noexcept {
    const auto it = std::find_if(layouts_.begin(), layouts_.end(),
        [id](const LayoutState& s) { return s.id == id; });
    return it == layouts_.end() ? 0.0F : it->spacing;
}
bool UiDocument::select(UiElementId id) noexcept {
    if (!find(id)) return false;
    selected_ = id; return true;
}
void UiDocument::clear_selection() noexcept { selected_ = 0; }
UiElementId UiDocument::selected() const noexcept { return selected_; }
bool UiDocument::modified() const noexcept { return modified_; }
std::uint64_t UiDocument::revision() const noexcept { return revision_; }
void UiDocument::mark_saved() noexcept { modified_ = false; }
void UiDocument::touch() noexcept {
    modified_ = true;
    if (revision_ != std::numeric_limits<std::uint64_t>::max()) ++revision_;
}
} // namespace mo2::editor
