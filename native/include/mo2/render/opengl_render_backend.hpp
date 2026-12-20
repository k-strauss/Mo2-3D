#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include "mo2/render/render_backend.hpp"
#include "mo2/render/opengl_renderer.hpp"

namespace mo2 {

// Adaptateur de compatibilité : conserve le renderer OpenGL 3.3 existant tout
// en l'exposant via l'interface RenderBackend.
class OpenGLRenderBackend final : public RenderBackend {
public:
    using ProcAddressLoader = OpenGLRenderer::ProcAddressLoader;

    OpenGLRenderBackend() = default;
    ~OpenGLRenderBackend() override;
    OpenGLRenderBackend(const OpenGLRenderBackend&) = delete;
    OpenGLRenderBackend& operator=(const OpenGLRenderBackend&) = delete;

    bool initialize(ProcAddressLoader loader, std::string* error = nullptr);
    RenderBackendType backend_type() const noexcept override;
    RenderCapabilities capabilities() const noexcept override;
    bool initialized() const noexcept override;
    void begin_frame(int width, int height,
                     const std::array<float, 4>& clear_color) override;
    bool create_mesh(const MeshData& source, RenderMeshHandle& handle,
                     std::string* error = nullptr) override;
    bool create_texture(const TextureData& source, RenderTextureHandle& handle,
                        std::string* error = nullptr) override;
    bool draw_mesh(RenderMeshHandle mesh, const std::array<float, 16>& mvp,
                   const PbrMaterial& material = PbrMaterial{},
                   const LightingEnvironment& lighting = LightingEnvironment{},
                   RenderTextureHandle albedo = {},
                   const ShadowMap* shadow = nullptr) override;
    void release_mesh(RenderMeshHandle& handle) noexcept override;
    void release_texture(RenderTextureHandle& handle) noexcept override;
    void shutdown() noexcept override;

private:
    std::uint64_t next_handle() noexcept;

    OpenGLRenderer renderer_;
    std::unordered_map<std::uint64_t, GpuMesh> meshes_;
    std::unordered_map<std::uint64_t, GpuTexture> textures_;
    std::uint64_t next_handle_{1};
};

} // namespace mo2
