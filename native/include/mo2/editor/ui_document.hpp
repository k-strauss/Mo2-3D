#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mo2::editor {

using UiElementId = std::uint64_t;

enum class UiWidgetKind : std::uint8_t { Panel, Label, Button, Image, ProgressBar };
enum class UiLayoutMode : std::uint8_t { Absolute, Horizontal, Vertical };
enum class UiAnchor : std::uint8_t {
    TopLeft, Top, TopRight, Left, Center, Right, BottomLeft, Bottom, BottomRight
};

struct UiRect {
    float x{0.0F};
    float y{0.0F};
    float width{100.0F};
    float height{40.0F};
};

struct UiColor {
    float r{1.0F};
    float g{1.0F};
    float b{1.0F};
    float a{1.0F};
};

struct UiElement {
    UiElementId id{0};
    UiElementId parent{0};
    UiWidgetKind kind{UiWidgetKind::Panel};
    std::string name;
    std::string text;
    UiRect rect{};
    UiColor color{};
    UiAnchor anchor{UiAnchor::TopLeft};
    bool visible{true};
    bool enabled{true};
};

class UiDocument {
public:
    UiDocument();

    UiElementId root_id() const noexcept;
    const UiElement* find(UiElementId id) const noexcept;
    const std::vector<UiElement>& elements() const noexcept;
    std::vector<UiElementId> children(UiElementId parent) const;

    UiElementId create_element(UiElementId parent, UiWidgetKind kind,
                               std::string name, std::string text = {});
    bool remove_element(UiElementId id);
    bool reparent(UiElementId id, UiElementId new_parent);
    bool set_rect(UiElementId id, UiRect rect);
    bool set_text(UiElementId id, std::string text);
    bool set_name(UiElementId id, std::string name);
    bool set_color(UiElementId id, UiColor color);
    bool set_anchor(UiElementId id, UiAnchor anchor);
    bool set_visible(UiElementId id, bool visible);
    bool set_enabled(UiElementId id, bool enabled);
    bool set_layout(UiElementId id, UiLayoutMode mode, float spacing);
    UiLayoutMode layout(UiElementId id) const noexcept;
    float spacing(UiElementId id) const noexcept;

    bool select(UiElementId id) noexcept;
    void clear_selection() noexcept;
    UiElementId selected() const noexcept;
    bool modified() const noexcept;
    std::uint64_t revision() const noexcept;
    void mark_saved() noexcept;

private:
    struct LayoutState {
        UiElementId id{0};
        UiLayoutMode mode{UiLayoutMode::Absolute};
        float spacing{0.0F};
    };
    UiElement* find_mutable(UiElementId id) noexcept;
    bool is_descendant(UiElementId candidate, UiElementId ancestor) const noexcept;
    void touch() noexcept;

    std::vector<UiElement> elements_;
    std::vector<LayoutState> layouts_;
    UiElementId next_id_{2};
    UiElementId selected_{0};
    bool modified_{false};
    std::uint64_t revision_{0};
};

} // namespace mo2::editor
