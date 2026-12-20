#include "mo2/render/opengl_render_backend.hpp"

#include <limits>
#include <utility>

namespace mo2 {

OpenGLRenderBackend::~OpenGLRenderBackend() {
    shutdown();
}

bool OpenGLRenderBackend::initialize(ProcAddressLoader loader, std::string* error) {
    return renderer_.initialize(loader, error);
}

RenderBackendType OpenGLRenderBackend::backend_type() const noexcept {
    return RenderBackendType::OpenGL;
}

RenderCapabilities OpenGLRenderBackend::capabilities() const noexcept {
    // Capacités conservatrices du chemin OpenGL 3.3 actuellement implémenté.
    return {false, false, false, 0, 1};
}

bool OpenGLRenderBackend::initialized() const noexcept {
    return renderer_.initialized();
}

void OpenGLRenderBackend::begin_frame(int width, int height,
                                      const std::array<float, 4>& clear_color) {
    renderer_.begin_frame(width, height, clear_color);
}

std::uint64_t OpenGLRenderBackend::next_handle() noexcept {
    if (next_handle_ == 0 || next_handle_ == std::numeric_limits<std::uint64_t>::max()) {
        return 0;
    }
    return next_handle_++;
}

bool OpenGLRenderBackend::create_mesh(const MeshData& source, RenderMeshHandle& handle,
                                      std::string* error) {
    if (!initialized()) {
        if (error) *error = "Le backend OpenGL n'est pas initialisé.";
        return false;
    }
    const auto id = next_handle();
    if (id == 0) {
        if (error) *error = "Espace des handles de rendu épuisé.";
        return false;
    }
    GpuMesh mesh;
    if (!renderer_.upload_mesh(source, mesh, error)) return false;
    meshes_.emplace(id, mesh);
    handle.value = id;
    return true;
}

bool OpenGLRenderBackend::create_texture(const TextureData& source,
                                         RenderTextureHandle& handle,
                                         std::string* error) {
    if (!initialized()) {
        if (error) *error = "Le backend OpenGL n'est pas initialisé.";
        return false;
    }
    const auto id = next_handle();
    if (id == 0) {
        if (error) *error = "Espace des handles de rendu épuisé.";
        return false;
    }
    GpuTexture texture;
    if (!renderer_.upload_texture(source, texture, error)) return false;
    textures_.emplace(id, texture);
    handle.value = id;
    return true;
}

bool OpenGLRenderBackend::draw_mesh(RenderMeshHandle mesh,
                                    const std::array<float, 16>& mvp,
                                    const PbrMaterial& material,
                                    const LightingEnvironment& lighting,
                                    RenderTextureHandle albedo,
                                    const ShadowMap* shadow) {
    if (!initialized() || !mesh) return false;
    const auto mesh_it = meshes_.find(mesh.value);
    if (mesh_it == meshes_.end()) return false;
    const GpuTexture* texture = nullptr;
    if (albedo) {
        const auto texture_it = textures_.find(albedo.value);
        if (texture_it == textures_.end()) return false;
        texture = &texture_it->second;
    }
    return renderer_.draw_mesh(mesh_it->second, mvp, material, lighting, texture, shadow);
}

void OpenGLRenderBackend::release_mesh(RenderMeshHandle& handle) noexcept {
    if (!handle) return;
    const auto it = meshes_.find(handle.value);
    if (it != meshes_.end()) {
        renderer_.release_mesh(it->second);
        meshes_.erase(it);
    }
    handle = {};
}

void OpenGLRenderBackend::release_texture(RenderTextureHandle& handle) noexcept {
    if (!handle) return;
    const auto it = textures_.find(handle.value);
    if (it != textures_.end()) {
        renderer_.release_texture(it->second);
        textures_.erase(it);
    }
    handle = {};
}

void OpenGLRenderBackend::shutdown() noexcept {
    for (auto& entry : meshes_) renderer_.release_mesh(entry.second);
    for (auto& entry : textures_) renderer_.release_texture(entry.second);
    meshes_.clear();
    textures_.clear();
    renderer_.shutdown();
    next_handle_ = 1;
}

} // namespace mo2
