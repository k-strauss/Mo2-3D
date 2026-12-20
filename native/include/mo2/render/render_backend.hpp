#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>

#include "mo2/render/opengl_renderer.hpp"

namespace mo2 {

enum class RenderBackendType : std::uint8_t {
    OpenGL,
    Vulkan,
    DirectX12,
    Metal,
    Custom
};

struct RenderCapabilities {
    bool supports_compute{false};
    bool supports_ray_tracing{false};
    bool supports_bindless_resources{false};
    std::uint32_t max_texture_size{0};
    std::uint32_t max_color_attachments{1};
};

struct RenderMeshHandle {
    std::uint64_t value{0};
    explicit operator bool() const noexcept { return value != 0; }
};

struct RenderTextureHandle {
    std::uint64_t value{0};
    explicit operator bool() const noexcept { return value != 0; }
};

// API indépendante du backend. Les handles sont opaques et ne sont pas des
// identifiants GPU natifs : seul le backend qui les a créés peut les utiliser.
class RenderBackend {
public:
    virtual ~RenderBackend() = default;
    virtual RenderBackendType backend_type() const noexcept = 0;
    virtual RenderCapabilities capabilities() const noexcept = 0;
    virtual bool initialized() const noexcept = 0;
    virtual void begin_frame(int width, int height,
                             const std::array<float, 4>& clear_color) = 0;
    virtual bool create_mesh(const MeshData& source, RenderMeshHandle& handle,
                             std::string* error = nullptr) = 0;
    virtual bool create_texture(const TextureData& source, RenderTextureHandle& handle,
                                std::string* error = nullptr) = 0;
    virtual bool draw_mesh(RenderMeshHandle mesh,
                           const std::array<float, 16>& mvp,
                           const PbrMaterial& material = PbrMaterial{},
                           const LightingEnvironment& lighting = LightingEnvironment{},
                           RenderTextureHandle albedo = {},
                           const ShadowMap* shadow = nullptr) = 0;
    virtual void release_mesh(RenderMeshHandle& handle) noexcept = 0;
    virtual void release_texture(RenderTextureHandle& handle) noexcept = 0;
    virtual void shutdown() noexcept = 0;
};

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
