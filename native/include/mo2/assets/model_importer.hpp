#pragma once

#include "mo2/render/opengl_renderer.hpp"
#include "mo2/animation/skeletal_animation.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace mo2 {

struct ModelImportResult {
    std::vector<MeshData> meshes;
    std::string format;
    std::string error;
    Skeleton skeleton;
    std::vector<AnimationClip> animations;

    bool success() const noexcept { return error.empty() && !meshes.empty(); }
};

// OBJ is supported by the built-in parser. glTF, GLB and FBX are supported
// when Mo2-3D is configured with the optional Assimp dependency.
ModelImportResult import_model(const std::filesystem::path& path);

bool model_format_supported(const std::filesystem::path& path) noexcept;
bool model_format_requires_assimp(const std::filesystem::path& path) noexcept;

} // namespace mo2
