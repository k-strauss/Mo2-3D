#pragma once

#include <array>
#include <cstdint>
#include <string>
#include "mo2/render/render_types.hpp"
#include "mo2/render/material.hpp"
#include "mo2/render/lighting.hpp"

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

} // namespace mo2
