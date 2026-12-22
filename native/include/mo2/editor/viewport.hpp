#pragma once

#include "mo2/core/camera.hpp"
#include "mo2/core/scene.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace mo2::editor {

struct ViewportDrawItem {
    EntityId entity{0};
    Mat4 world_matrix{Mat4::identity()};
    Mat4 model_view_projection{Mat4::identity()};
    bool selected{false};
};

struct ViewportFrame {
    int width{0};
    int height{0};
    std::array<float, 4> clear_color{0.12F, 0.13F, 0.15F, 1.0F};
    Mat4 view_projection{Mat4::identity()};
    std::vector<ViewportDrawItem> draw_items;
};

// Prépare les données d'une frame d'éditeur. Le backend graphique reste
// responsable de la fenêtre, des ressources GPU et des draw calls.
class EditorViewport {
public:
    EditorViewport() noexcept;

    bool resize(int width, int height) noexcept;
    int width() const noexcept;
    int height() const noexcept;

    bool set_clear_color(const std::array<float, 4>& color) noexcept;
    const std::array<float, 4>& clear_color() const noexcept;

    Camera& camera() noexcept;
    const Camera& camera() const noexcept;

    bool select_entity(const Scene& scene, EntityId entity) noexcept;
    void clear_selection() noexcept;
    std::optional<EntityId> selected_entity() const noexcept;

    bool screen_point_to_ray(float x, float y, Ray& ray) const noexcept;
    ViewportFrame build_frame(const Scene& scene) const;

private:
    int width_{1280};
    int height_{720};
    std::array<float, 4> clear_color_{0.12F, 0.13F, 0.15F, 1.0F};
    Camera camera_{};
    std::optional<EntityId> selected_entity_{};
};

} // namespace mo2::editor
