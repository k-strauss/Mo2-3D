#include "mo2/editor/material_document.hpp"

#include <cctype>
#include <limits>
#include <utility>

namespace mo2::editor {

MaterialDocument::MaterialDocument(std::string name) : name_(std::move(name)) {
    if (name_.empty()) name_ = "Material";
}
const std::string& MaterialDocument::name() const noexcept { return name_; }
const PbrMaterial& MaterialDocument::material() const noexcept { return material_; }
const PbrTextureBindings& MaterialDocument::textures() const noexcept { return textures_; }
const ShaderSource& MaterialDocument::shader() const noexcept { return shader_; }
bool MaterialDocument::has_custom_shader() const noexcept { return has_custom_shader_; }
bool MaterialDocument::modified() const noexcept { return modified_; }
std::uint64_t MaterialDocument::revision() const noexcept { return revision_; }

void MaterialDocument::touch() noexcept {
    modified_ = true;
    if (revision_ != std::numeric_limits<std::uint64_t>::max()) ++revision_;
}
bool MaterialDocument::rename(std::string name) {
    if (name.empty() || name == name_) return false;
    name_ = std::move(name);
    touch();
    return true;
}
bool MaterialDocument::set_material(const PbrMaterial& material) noexcept {
    if (!is_valid_material(material)) return false;
    material_ = material;
    touch();
    return true;
}
bool MaterialDocument::set_textures(const PbrTextureBindings& textures) noexcept {
    if (textures_.base_color == textures.base_color &&\n        textures_.metallic_roughness == textures.metallic_roughness &&\n        textures_.normal == textures.normal && textures_.occlusion == textures.occlusion &&\n        textures_.emissive == textures.emissive) return false;
    textures_ = textures;
    touch();
    return true;
}
bool MaterialDocument::set_shader(ShaderStage stage, std::string source) {
    std::string error;
    if (!validate_shader_source(stage, source, error)) return false;
    if (has_custom_shader_ && shader_.stage == stage && shader_.source == source) return false;
    shader_ = {stage, std::move(source)};
    has_custom_shader_ = true;
    touch();
    return true;
}
void MaterialDocument::clear_shader() noexcept {
    if (!has_custom_shader_) return;
    has_custom_shader_ = false;
    shader_ = {};
    touch();
}
void MaterialDocument::mark_saved() noexcept { modified_ = false; }

PbrShaderFeatures MaterialDocument::shader_features() const noexcept {
    return make_pbr_shader_features(material_, textures_);
}
std::uint32_t MaterialDocument::shader_variant_key() const noexcept {
    return pbr_shader_feature_mask(shader_features());
}

bool MaterialDocument::validate_shader_source(ShaderStage stage, std::string_view source,
                                               std::string& error) {
    error.clear();
    if (stage != ShaderStage::Vertex && stage != ShaderStage::Fragment &&
        stage != ShaderStage::Compute) {
        error = "Unknown shader stage.";
        return false;
    }
    if (source.empty()) {
        error = "Shader source is empty.";
        return false;
    }
    int braces = 0;
    bool in_string = false;
    bool escaped = false;
    for (const char ch : source) {
        if (in_string) {
            if (escaped) escaped = false;
            else if (ch == '\\') escaped = true;
            else if (ch == '"') in_string = false;
            continue;
        }
        if (ch == '"') { in_string = true; continue; }
        if (ch == '{') ++braces;
        else if (ch == '}' && --braces < 0) {
            error = "Unexpected closing brace.";
            return false;
        }
    }
    if (in_string) {
        error = "Unterminated string literal.";
        return false;
    }
    if (braces != 0) {
        error = "Unbalanced braces.";
        return false;
    }
    return true;
}

} // namespace mo2::editor
