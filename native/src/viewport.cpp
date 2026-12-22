#include "mo2/editor/viewport.hpp"

#include <cmath>

namespace mo2::editor {

EditorViewport::EditorViewport() noexcept {
    camera_.set_viewport(width_, height_);
}

bool EditorViewport::resize(int width, int height) noexcept {
    if (width <= 0 || height <= 0) return false;
    if (!camera_.set_viewport(width, height)) return false;
    width_ = width;
    height_ = height;
    return true;
}

int EditorViewport::width() const noexcept { return width_; }
int EditorViewport::height() const noexcept { return height_; }

bool EditorViewport::set_clear_color(const std::array<float, 4>& color) noexcept {
    for (const float channel : color) {
        if (!std::isfinite(channel) || channel < 0.0F || channel > 1.0F) return false;
    }
    clear_color_ = color;
    return true;
}

const std::array<float, 4>& EditorViewport::clear_color() const noexcept {
    return clear_color_;
}

Camera& EditorViewport::camera() noexcept { return camera_; }
const Camera& EditorViewport::camera() const noexcept { return camera_; }

bool EditorViewport::select_entity(const Scene& scene, EntityId entity) noexcept {
    if (scene.find_entity(entity) == nullptr) return false;
    selected_entity_ = entity;
    return true;
}

void EditorViewport::clear_selection() noexcept { selected_entity_.reset(); }

std::optional<EntityId> EditorViewport::selected_entity() const noexcept {
    return selected_entity_;
}

bool EditorViewport::screen_point_to_ray(float x, float y, Ray& ray) const noexcept {
    if (width_ <= 0 || height_ <= 0 || !std::isfinite(x) || !std::isfinite(y)) return false;
    return camera_.screen_point_to_ray(x, y, width_, height_, ray);
}

ViewportFrame EditorViewport::build_frame(const Scene& scene) const {
    ViewportFrame frame;
    frame.width = width_;
    frame.height = height_;
    frame.clear_color = clear_color_;
    frame.view_projection = camera_.view_projection_matrix();
    frame.draw_items.reserve(scene.entity_count());

    for (EntityId id = 1; id != 0; ++id) {
        const Entity* entity = scene.find_entity(id);
        if (entity == nullptr) {
            if (id > scene.entity_count() + 1024U) break;
            continue;
        }
        if (!entity->active) continue;
        const auto world = scene.world_matrix(id);
        if (!world) continue;
        ViewportDrawItem item;
        item.entity = id;
        item.world_matrix = *world;
        item.model_view_projection = frame.view_projection * *world;
        item.selected = selected_entity_ && *selected_entity_ == id;
        frame.draw_items.push_back(item);
    }
    return frame;
}

} // namespace mo2::editor
