#pragma once

#include "mo2/render/pbr_pipeline.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace mo2::editor {

enum class ShaderStage : std::uint8_t { Vertex, Fragment, Compute };

struct ShaderSource {
    ShaderStage stage{ShaderStage::Fragment};
    std::string source;
};

// État éditable d'un matériau PBR. Les identifiants de textures restent opaques
// et sont interprétés par le backend de rendu.
class MaterialDocument {
public:
    explicit MaterialDocument(std::string name = "Material");

    const std::string& name() const noexcept;
    const PbrMaterial& material() const noexcept;
    const PbrTextureBindings& textures() const noexcept;
    const ShaderSource& shader() const noexcept;
    bool has_custom_shader() const noexcept;
    bool modified() const noexcept;
    std::uint64_t revision() const noexcept;

    bool rename(std::string name);
    bool set_material(const PbrMaterial& material) noexcept;
    bool set_textures(const PbrTextureBindings& textures) noexcept;
    bool set_shader(ShaderStage stage, std::string source);
    void clear_shader() noexcept;
    void mark_saved() noexcept;

    PbrShaderFeatures shader_features() const noexcept;
    std::uint32_t shader_variant_key() const noexcept;

    // Validation structurelle locale uniquement : elle ne compile pas le shader.
    static bool validate_shader_source(ShaderStage stage, std::string_view source,
                                       std::string& error);

private:
    void touch() noexcept;

    std::string name_;
    PbrMaterial material_{};
    PbrTextureBindings textures_{};
    ShaderSource shader_{};
    bool has_custom_shader_{false};
    bool modified_{false};
    std::uint64_t revision_{0};
};

} // namespace mo2::editor
