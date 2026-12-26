#include "mo2/editor/material_document.hpp"

#include <cassert>
#include <iostream>

using namespace mo2;
using namespace mo2::editor;

int main() {
    MaterialDocument document("Stone");
    assert(document.name() == "Stone");
    assert(!document.modified());
    assert(document.material().metallic == 0.0F);
    assert(document.material().roughness == 0.5F);

    PbrMaterial material = document.material();
    material.metallic = 0.8F;
    material.roughness = 0.25F;
    material.alpha_mode = PbrAlphaMode::Blend;
    material.double_sided = true;
    assert(document.set_material(material));
    assert(document.modified());
    assert(document.shader_features().alpha_blend);
    assert(document.shader_features().double_sided);

    PbrTextureBindings textures;
    textures.normal = 42;
    textures.base_color = 7;
    assert(document.set_textures(textures));
    const auto features = document.shader_features();
    assert(features.base_color_texture && features.normal_texture);
    assert(document.shader_variant_key() == pbr_shader_feature_mask(features));

    const auto revision = document.revision();
    PbrMaterial invalid = material;
    invalid.roughness = 2.0F;
    assert(!document.set_material(invalid));
    assert(document.revision() == revision);

    assert(document.rename("Polished Stone"));
    assert(!document.rename(""));
    std::string error;
    assert(MaterialDocument::validate_shader_source(
        ShaderStage::Fragment, "void main() { vec4 c = vec4(1.0); }", error));
    assert(document.set_shader(ShaderStage::Fragment,
        "void main() { vec4 c = vec4(1.0); }"));
    assert(document.has_custom_shader());
    assert(!document.set_shader(ShaderStage::Vertex, "void main() {"));
    assert(!document.set_shader(ShaderStage::Compute, "void main() { } }"));
    assert(!document.set_shader(ShaderStage::Fragment, ""));
    assert(document.has_custom_shader());
    document.clear_shader();
    assert(!document.has_custom_shader());

    document.mark_saved();
    assert(!document.modified());
    assert(document.revision() > 0);
    std::cout << "Mo2-3D material document tests passed\n";
}
