#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "mo2/render/material.hpp"
#include "mo2/render/lighting.hpp"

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

struct GpuMesh {
    std::uint32_t vertex_array{0};
    std::uint32_t vertex_buffer{0};
    std::uint32_t index_buffer{0};
    std::uint32_t index_count{0};

    bool valid() const noexcept {
        return vertex_array != 0 && vertex_buffer != 0 &&
               index_buffer != 0 && index_count != 0;
    }
};

// The caller must create and make current an OpenGL 3.3+ context before
// initialize(), and keep it current while using or releasing GPU resources.
class OpenGLRenderer {
public:
    using ProcAddressLoader = void* (*)(const char* name);

    OpenGLRenderer();
    ~OpenGLRenderer();

    OpenGLRenderer(const OpenGLRenderer&) = delete;
    OpenGLRenderer& operator=(const OpenGLRenderer&) = delete;

    bool initialize(ProcAddressLoader loader, std::string* error = nullptr);
    bool initialized() const noexcept;

    void begin_frame(int width, int height,
                     const std::array<float, 4>& clear_color);
    bool upload_mesh(const MeshData& source, GpuMesh& destination,
                     std::string* error = nullptr);
    bool upload_texture(const TextureData& source, GpuTexture& destination,
                        std::string* error = nullptr);
    bool draw_mesh(const GpuMesh& mesh,
                   const std::array<float, 16>& mvp) const;
    bool draw_mesh(const GpuMesh& mesh, const std::array<float, 16>& mvp,
                   const PbrMaterial& material,
                   const GpuTexture* albedo = nullptr) const;
    bool draw_mesh(const GpuMesh& mesh, const std::array<float, 16>& mvp,
                   const PbrMaterial& material, const LightingEnvironment& lighting,
                   const GpuTexture* albedo = nullptr,
                   const ShadowMap* shadow = nullptr) const;
    void release_texture(GpuTexture& texture) noexcept;
    void release_mesh(GpuMesh& mesh) noexcept;
    void shutdown() noexcept;

private:
    struct Api;
    Api* api_{nullptr};
    std::uint32_t program_{0};
    int mvp_location_{-1};
    int base_color_location_{-1};
    int metallic_location_{-1};
    int roughness_location_{-1};
    int emissive_location_{-1};
    int opacity_location_{-1};
    int has_texture_location_{-1};
    int albedo_sampler_location_{-1};
    int ambient_location_{-1};
    int directional_count_location_{-1};
    int point_count_location_{-1};
    int directional_direction_location_{-1};
    int directional_color_location_{-1};
    int point_position_range_location_{-1};
    int point_color_intensity_location_{-1};
    int light_mvp_location_{-1};
    int shadow_sampler_location_{-1};
    int shadow_enabled_location_{-1};
    int shadow_bias_location_{-1};
};

} // namespace mo2
