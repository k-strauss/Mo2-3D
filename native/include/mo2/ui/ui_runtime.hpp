#pragma once

#include "mo2/editor/ui_document.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mo2::ui {

struct Rect {
    float x{0.0F};
    float y{0.0F};
    float width{0.0F};
    float height{0.0F};
};

struct Viewport {
    float width{1920.0F};
    float height{1080.0F};
};

struct DrawCommand {
    editor::UiElementId id{0};
    editor::UiWidgetKind kind{editor::UiWidgetKind::Panel};
    Rect bounds{};
    editor::UiColor color{};
    std::string text;
    bool enabled{true};
};

enum class EventType : std::uint8_t { Click };

struct UiEvent {
    EventType type{EventType::Click};
    editor::UiElementId target{0};
};

struct Frame {
    std::vector<DrawCommand> commands;
    float scale_x{1.0F};
    float scale_y{1.0F};
};

class UiRuntime {
public:
    // Resolves anchors and horizontal/vertical containers into viewport-space draw commands.
    Frame build_frame(const editor::UiDocument& document, Viewport viewport) const;

    // Pointer coordinates are in viewport pixels. Events are emitted on release
    // only when the pointer is released over the same enabled Button pressed.
    editor::UiElementId hit_test(float x, float y) const noexcept;
    editor::UiElementId hovered() const noexcept;
    void pointer_move(float x, float y) noexcept;
    bool pointer_down(float x, float y) noexcept;
    std::optional<UiEvent> pointer_up(float x, float y) noexcept;
    void cancel_pointer() noexcept;

    const Frame& frame() const noexcept;

private:
    Frame frame_{};
    editor::UiElementId hovered_{0};
    editor::UiElementId pressed_{0};
};

} // namespace mo2::ui
