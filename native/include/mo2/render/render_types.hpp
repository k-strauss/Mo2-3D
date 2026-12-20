#pragma once

#include <cstdint>
#include <vector>

namespace mo2 {

struct RenderVertex {
    float position[3]{0.0F, 0.0F, 0.0F};
    float color[4]{1.0F, 1.0F, 1.0F, 1.0F};
    float normal[3]{0.0F, 0.0F, 1.0F};
    float uv[2]{0.0F, 0.0F};
    std::uint16_t bone_indices[4]{};
    float bone_weights[4]{};
};

struct MeshData {
    std::vector<RenderVertex> vertices;
    std::vector<std::uint32_t> indices;
};

bool is_valid_mesh(const MeshData& mesh) noexcept;

} // namespace mo2
