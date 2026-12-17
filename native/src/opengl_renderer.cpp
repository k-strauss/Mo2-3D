#include "mo2/render/opengl_renderer.hpp"

#include <cstddef>
#include <limits>
#include <new>
#include <utility>

#if defined(_WIN32)
#define MO2_GL_CALL __stdcall
#else
#define MO2_GL_CALL
#endif

namespace mo2 {
namespace {

using GLenum = std::uint32_t;
using GLuint = std::uint32_t;
using GLint = std::int32_t;
using GLsizei = std::int32_t;
using GLchar = char;
using GLboolean = std::uint8_t;
using GLsizeiptr = std::ptrdiff_t;
using GLfloat = float;

constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
constexpr GLenum GL_LINK_STATUS = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;
constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
constexpr GLenum GL_STATIC_DRAW = 0x88E4;
constexpr GLenum GL_FLOAT = 0x1406;
constexpr GLenum GL_FALSE = 0;
constexpr GLenum GL_TRIANGLES = 0x0004;
constexpr GLenum GL_UNSIGNED_INT = 0x1405;
constexpr GLenum GL_COLOR_BUFFER_BIT = 0x00004000;
constexpr GLenum GL_DEPTH_BUFFER_BIT = 0x00000100;
constexpr GLenum GL_DEPTH_TEST = 0x0B71;
constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
constexpr GLenum GL_TEXTURE0 = 0x84C0;
constexpr GLenum GL_RGBA = 0x1908;
constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
constexpr GLenum GL_LINEAR = 0x2601;
constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
constexpr GLenum GL_REPEAT = 0x2901;
constexpr GLenum GL_TEXTURE1 = 0x84C1;

template <typename Function>
bool load_function(Function& target, OpenGLRenderer::ProcAddressLoader loader,
                   const char* name) {
    target = reinterpret_cast<Function>(loader(name));
    return target != nullptr;
}

const char* vertex_shader_source = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec3 aNormal;
layout(location = 3) in vec2 aUv;
uniform mat4 uMvp;
out vec4 vertexColor;
out vec3 vertexNormal;
out vec2 vertexUv;
out vec3 vertexPosition;
out vec4 shadowPosition;
uniform mat4 uLightMvp;
void main() {
    gl_Position = uMvp * vec4(aPosition, 1.0);
    vertexColor = aColor;
    vertexNormal = aNormal;
    vertexUv = aUv;
    vertexPosition = aPosition;
    shadowPosition = uLightMvp * vec4(aPosition, 1.0);
}
)GLSL";

const char* fragment_shader_source = R"GLSL(
#version 330 core
in vec4 vertexColor;
in vec3 vertexNormal;
in vec2 vertexUv;
in vec3 vertexPosition;
in vec4 shadowPosition;
uniform vec4 uBaseColor;
uniform float uMetallic;
uniform float uRoughness;
uniform vec3 uEmissive;
uniform float uOpacity;
uniform int uHasAlbedoTexture;
uniform sampler2D uAlbedoTexture;
uniform vec3 uAmbient;
uniform int uDirectionalCount;
uniform int uPointCount;
uniform vec4 uDirectionalDirections[4];
uniform vec4 uDirectionalColors[4];
uniform vec4 uPointPositionsRanges[8];
uniform vec4 uPointColorsIntensities[8];
uniform sampler2D uShadowMap;
uniform int uShadowEnabled;
uniform float uShadowBias;
out vec4 fragmentColor;
float shadow_visibility() {
    if (uShadowEnabled == 0) return 1.0;
    vec3 projected = shadowPosition.xyz / max(shadowPosition.w, 0.00001);
    projected = projected * 0.5 + 0.5;
    if (projected.z > 1.0 || projected.x < 0.0 || projected.x > 1.0 ||
        projected.y < 0.0 || projected.y > 1.0) return 1.0;
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float visible = 0.0;
    for (int x=-1; x<=1; ++x) for (int y=-1; y<=1; ++y) {
        float closest = texture(uShadowMap, projected.xy + vec2(x,y)*texel).r;
        visible += projected.z - uShadowBias <= closest ? 1.0 : 0.0;
    }
    return visible / 9.0;
}
void main() {
    vec4 albedo = uBaseColor * vertexColor;
    if (uHasAlbedoTexture == 1) albedo *= texture(uAlbedoTexture, vertexUv);
    vec3 n = normalize(vertexNormal);
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    vec3 f0 = mix(vec3(0.04), albedo.rgb, uMetallic);
    vec3 lit = albedo.rgb * uAmbient * (1.0 - uMetallic) + uEmissive;
    for (int i=0; i<uDirectionalCount; ++i) {
        vec3 l = normalize(-uDirectionalDirections[i].xyz);
        float ndotl = max(dot(n,l),0.0);
        vec3 h = normalize(l+viewDir);
        float spec = pow(max(dot(n,h),0.0),mix(128.0,4.0,uRoughness));
        lit += (albedo.rgb*(1.0-uMetallic)*ndotl + f0*spec*(1.0-0.5*uRoughness))
               * uDirectionalColors[i].rgb * uDirectionalColors[i].a;
    }
    for (int i=0; i<uPointCount; ++i) {
        vec3 delta = uPointPositionsRanges[i].xyz - vertexPosition;
        float range = uPointPositionsRanges[i].w;
        vec3 lvec = delta;
        float distanceToLight = length(lvec);
        vec3 l = distanceToLight > 0.0001 ? lvec/distanceToLight : vec3(0.0,1.0,0.0);
        float attenuation = max(1.0-distanceToLight/range,0.0);
        attenuation = attenuation*attenuation / max(distanceToLight*distanceToLight,0.01);
        float ndotl = max(dot(n,l),0.0);
        vec3 h = normalize(l+viewDir);
        float spec = pow(max(dot(n,h),0.0),mix(128.0,4.0,uRoughness));
        lit += (albedo.rgb*(1.0-uMetallic)*ndotl + f0*spec*(1.0-0.5*uRoughness))
               * uPointColorsIntensities[i].rgb * uPointColorsIntensities[i].a * attenuation;
    }
    lit *= shadow_visibility();
    fragmentColor = vec4(lit, albedo.a * uOpacity);
}
)GLSL";

} // namespace

struct OpenGLRenderer::Api {
    GLuint (MO2_GL_CALL *CreateShader)(GLenum){};
    void (MO2_GL_CALL *ShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*){};
    void (MO2_GL_CALL *CompileShader)(GLuint){};
    void (MO2_GL_CALL *GetShaderiv)(GLuint, GLenum, GLint*){};
    void (MO2_GL_CALL *GetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*){};
    void (MO2_GL_CALL *DeleteShader)(GLuint){};
    GLuint (MO2_GL_CALL *CreateProgram)(){};
    void (MO2_GL_CALL *AttachShader)(GLuint, GLuint){};
    void (MO2_GL_CALL *LinkProgram)(GLuint){};
    void (MO2_GL_CALL *GetProgramiv)(GLuint, GLenum, GLint*){};
    void (MO2_GL_CALL *GetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*){};
    void (MO2_GL_CALL *DeleteProgram)(GLuint){};
    GLint (MO2_GL_CALL *GetUniformLocation)(GLuint, const GLchar*){};
    void (MO2_GL_CALL *UniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*){};
    void (MO2_GL_CALL *Uniform4fv)(GLint, GLsizei, const GLfloat*){};
    void (MO2_GL_CALL *Uniform3fv)(GLint, GLsizei, const GLfloat*){};
    void (MO2_GL_CALL *Uniform1f)(GLint, GLfloat){};
    void (MO2_GL_CALL *Uniform1i)(GLint, GLint){};
    void (MO2_GL_CALL *Uniform2i)(GLint, GLint, GLint){};
    void (MO2_GL_CALL *GenTextures)(GLsizei, GLuint*){};
    void (MO2_GL_CALL *BindTexture)(GLenum, GLuint){};
    void (MO2_GL_CALL *DeleteTextures)(GLsizei, const GLuint*){};
    void (MO2_GL_CALL *TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*){};
    void (MO2_GL_CALL *TexParameteri)(GLenum, GLenum, GLint){};
    void (MO2_GL_CALL *ActiveTexture)(GLenum){};
    void (MO2_GL_CALL *GenVertexArrays)(GLsizei, GLuint*){};
    void (MO2_GL_CALL *BindVertexArray)(GLuint){};
    void (MO2_GL_CALL *DeleteVertexArrays)(GLsizei, const GLuint*){};
    void (MO2_GL_CALL *GenBuffers)(GLsizei, GLuint*){};
    void (MO2_GL_CALL *BindBuffer)(GLenum, GLuint){};
    void (MO2_GL_CALL *BufferData)(GLenum, GLsizeiptr, const void*, GLenum){};
    void (MO2_GL_CALL *DeleteBuffers)(GLsizei, const GLuint*){};
    void (MO2_GL_CALL *EnableVertexAttribArray)(GLuint){};
    void (MO2_GL_CALL *VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*){};
    void (MO2_GL_CALL *UseProgram)(GLuint){};
    void (MO2_GL_CALL *DrawElements)(GLenum, GLsizei, GLenum, const void*){};
    void (MO2_GL_CALL *Viewport)(GLint, GLint, GLsizei, GLsizei){};
    void (MO2_GL_CALL *ClearColor)(GLfloat, GLfloat, GLfloat, GLfloat){};
    void (MO2_GL_CALL *Clear)(GLenum){};
    void (MO2_GL_CALL *Enable)(GLenum){};
};

bool is_valid_mesh(const MeshData& mesh) noexcept {
    if (mesh.vertices.size() < 3 || mesh.indices.size() < 3 ||
        mesh.indices.size() % 3 != 0 ||
        mesh.indices.size() > static_cast<std::size_t>(
            std::numeric_limits<GLsizei>::max())) {
        return false;
    }
    for (const auto index : mesh.indices) {
        if (index >= mesh.vertices.size()) {
            return false;
        }
    }
    return true;
}

OpenGLRenderer::OpenGLRenderer() = default;

OpenGLRenderer::~OpenGLRenderer() {
    shutdown();
}

bool OpenGLRenderer::initialize(ProcAddressLoader loader, std::string* error) {
    if (initialized()) {
        return true;
    }
    if (loader == nullptr) {
        if (error) *error = "Le chargeur OpenGL est nul.";
        return false;
    }

    auto* api = new (std::nothrow) Api{};
    if (api == nullptr) {
        if (error) *error = "Impossible d'allouer la table de fonctions OpenGL.";
        return false;
    }

#define MO2_LOAD_GL(member, symbol) \
    if (!load_function(api->member, loader, "gl" #member)) { \
        if (error) *error = "Fonction OpenGL absente : gl" #member; \
        delete api; \
        return false; \
    }
    MO2_LOAD_GL(CreateShader, CreateShader)
    MO2_LOAD_GL(ShaderSource, ShaderSource)
    MO2_LOAD_GL(CompileShader, CompileShader)
    MO2_LOAD_GL(GetShaderiv, GetShaderiv)
    MO2_LOAD_GL(GetShaderInfoLog, GetShaderInfoLog)
    MO2_LOAD_GL(DeleteShader, DeleteShader)
    MO2_LOAD_GL(CreateProgram, CreateProgram)
    MO2_LOAD_GL(AttachShader, AttachShader)
    MO2_LOAD_GL(LinkProgram, LinkProgram)
    MO2_LOAD_GL(GetProgramiv, GetProgramiv)
    MO2_LOAD_GL(GetProgramInfoLog, GetProgramInfoLog)
    MO2_LOAD_GL(DeleteProgram, DeleteProgram)
    MO2_LOAD_GL(GetUniformLocation, GetUniformLocation)
    MO2_LOAD_GL(UniformMatrix4fv, UniformMatrix4fv)
    MO2_LOAD_GL(Uniform4fv, Uniform4fv)
    MO2_LOAD_GL(Uniform3fv, Uniform3fv)
    MO2_LOAD_GL(Uniform1f, Uniform1f)
    MO2_LOAD_GL(Uniform1i, Uniform1i)
    MO2_LOAD_GL(Uniform2i, Uniform2i)
    MO2_LOAD_GL(GenTextures, GenTextures)
    MO2_LOAD_GL(BindTexture, BindTexture)
    MO2_LOAD_GL(DeleteTextures, DeleteTextures)
    MO2_LOAD_GL(TexImage2D, TexImage2D)
    MO2_LOAD_GL(TexParameteri, TexParameteri)
    MO2_LOAD_GL(ActiveTexture, ActiveTexture)
    MO2_LOAD_GL(GenVertexArrays, GenVertexArrays)
    MO2_LOAD_GL(BindVertexArray, BindVertexArray)
    MO2_LOAD_GL(DeleteVertexArrays, DeleteVertexArrays)
    MO2_LOAD_GL(GenBuffers, GenBuffers)
    MO2_LOAD_GL(BindBuffer, BindBuffer)
    MO2_LOAD_GL(BufferData, BufferData)
    MO2_LOAD_GL(DeleteBuffers, DeleteBuffers)
    MO2_LOAD_GL(EnableVertexAttribArray, EnableVertexAttribArray)
    MO2_LOAD_GL(VertexAttribPointer, VertexAttribPointer)
    MO2_LOAD_GL(UseProgram, UseProgram)
    MO2_LOAD_GL(DrawElements, DrawElements)
    MO2_LOAD_GL(Viewport, Viewport)
    MO2_LOAD_GL(ClearColor, ClearColor)
    MO2_LOAD_GL(Clear, Clear)
    MO2_LOAD_GL(Enable, Enable)
#undef MO2_LOAD_GL

    api_ = api;
    const auto compile = [this, error](GLenum type, const char* source) -> GLuint {
        const GLuint shader = api_->CreateShader(type);
        api_->ShaderSource(shader, 1, &source, nullptr);
        api_->CompileShader(shader);
        GLint status = 0;
        api_->GetShaderiv(shader, GL_COMPILE_STATUS, &status);
        if (status == 0) {
            GLint length = 0;
            api_->GetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::string log(length > 1 ? static_cast<std::size_t>(length) : 1, '\0');
            api_->GetShaderInfoLog(shader, length, nullptr, log.data());
            if (error) *error = "Échec de compilation du shader : " + log;
            api_->DeleteShader(shader);
            return 0;
        }
        return shader;
    };

    const GLuint vertex_shader = compile(GL_VERTEX_SHADER, vertex_shader_source);
    if (vertex_shader == 0) {
        shutdown();
        return false;
    }
    const GLuint fragment_shader = compile(GL_FRAGMENT_SHADER, fragment_shader_source);
    if (fragment_shader == 0) {
        api_->DeleteShader(vertex_shader);
        shutdown();
        return false;
    }

    program_ = api_->CreateProgram();
    api_->AttachShader(program_, vertex_shader);
    api_->AttachShader(program_, fragment_shader);
    api_->LinkProgram(program_);
    api_->DeleteShader(vertex_shader);
    api_->DeleteShader(fragment_shader);

    GLint linked = 0;
    api_->GetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (linked == 0) {
        GLint length = 0;
        api_->GetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
        std::string log(length > 1 ? static_cast<std::size_t>(length) : 1, '\0');
        api_->GetProgramInfoLog(program_, length, nullptr, log.data());
        if (error) *error = "Échec de liaison du shader : " + log;
        shutdown();
        return false;
    }

    mvp_location_ = api_->GetUniformLocation(program_, "uMvp");
    base_color_location_ = api_->GetUniformLocation(program_, "uBaseColor");
    metallic_location_ = api_->GetUniformLocation(program_, "uMetallic");
    roughness_location_ = api_->GetUniformLocation(program_, "uRoughness");
    emissive_location_ = api_->GetUniformLocation(program_, "uEmissive");
    opacity_location_ = api_->GetUniformLocation(program_, "uOpacity");
    has_texture_location_ = api_->GetUniformLocation(program_, "uHasAlbedoTexture");
    albedo_sampler_location_ = api_->GetUniformLocation(program_, "uAlbedoTexture");
    ambient_location_ = api_->GetUniformLocation(program_, "uAmbient");
    directional_count_location_ = api_->GetUniformLocation(program_, "uDirectionalCount");
    point_count_location_ = api_->GetUniformLocation(program_, "uPointCount");
    directional_direction_location_ = api_->GetUniformLocation(program_, "uDirectionalDirections[0]");
    directional_color_location_ = api_->GetUniformLocation(program_, "uDirectionalColors[0]");
    point_position_range_location_ = api_->GetUniformLocation(program_, "uPointPositionsRanges[0]");
    point_color_intensity_location_ = api_->GetUniformLocation(program_, "uPointColorsIntensities[0]");
    light_mvp_location_ = api_->GetUniformLocation(program_, "uLightMvp");
    shadow_sampler_location_ = api_->GetUniformLocation(program_, "uShadowMap");
    shadow_enabled_location_ = api_->GetUniformLocation(program_, "uShadowEnabled");
    shadow_bias_location_ = api_->GetUniformLocation(program_, "uShadowBias");
    if (mvp_location_ < 0 || base_color_location_ < 0 || metallic_location_ < 0 || roughness_location_ < 0 || emissive_location_ < 0 || opacity_location_ < 0 || has_texture_location_ < 0 || albedo_sampler_location_ < 0 || ambient_location_ < 0 || directional_count_location_ < 0 || point_count_location_ < 0 || directional_direction_location_ < 0 || directional_color_location_ < 0 || point_position_range_location_ < 0 || point_color_intensity_location_ < 0 || light_mvp_location_ < 0 || shadow_sampler_location_ < 0 || shadow_enabled_location_ < 0 || shadow_bias_location_ < 0) {
        if (error) *error = "Uniforme uMvp introuvable dans le shader.";
        shutdown();
        return false;
    }
    return true;
}

bool OpenGLRenderer::initialized() const noexcept {
    return api_ != nullptr && program_ != 0;
}

void OpenGLRenderer::begin_frame(int width, int height,
                                 const std::array<float, 4>& clear_color) {
    if (!initialized() || width <= 0 || height <= 0) return;
    api_->Viewport(0, 0, width, height);
    api_->Enable(GL_DEPTH_TEST);
    api_->ClearColor(clear_color[0], clear_color[1],
                     clear_color[2], clear_color[3]);
    api_->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

bool OpenGLRenderer::upload_mesh(const MeshData& source, GpuMesh& destination,
                                std::string* error) {
    if (!initialized()) {
        if (error) *error = "Le renderer OpenGL n'est pas initialisé.";
        return false;
    }
    if (!is_valid_mesh(source)) {
        if (error) *error = "Maillage invalide : indices triangulés hors limites.";
        return false;
    }
    if (destination.valid()) release_mesh(destination);

    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    api_->GenVertexArrays(1, &vao);
    api_->GenBuffers(1, &vbo);
    api_->GenBuffers(1, &ebo);
    if (vao == 0 || vbo == 0 || ebo == 0) {
        if (ebo) api_->DeleteBuffers(1, &ebo);
        if (vbo) api_->DeleteBuffers(1, &vbo);
        if (vao) api_->DeleteVertexArrays(1, &vao);
        if (error) *error = "OpenGL n'a pas pu créer les buffers du maillage.";
        return false;
    }

    api_->BindVertexArray(vao);
    api_->BindBuffer(GL_ARRAY_BUFFER, vbo);
    api_->BufferData(GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(source.vertices.size() * sizeof(RenderVertex)),
        source.vertices.data(), GL_STATIC_DRAW);
    api_->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    api_->BufferData(GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(source.indices.size() * sizeof(std::uint32_t)),
        source.indices.data(), GL_STATIC_DRAW);

    api_->EnableVertexAttribArray(0);
    api_->VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
        static_cast<GLsizei>(sizeof(RenderVertex)),
        reinterpret_cast<const void*>(offsetof(RenderVertex, position)));
    api_->EnableVertexAttribArray(1);
    api_->VertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE,
        static_cast<GLsizei>(sizeof(RenderVertex)),
        reinterpret_cast<const void*>(offsetof(RenderVertex, color)));
    api_->EnableVertexAttribArray(2);
    api_->VertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(RenderVertex)), reinterpret_cast<const void*>(offsetof(RenderVertex, normal)));
    api_->EnableVertexAttribArray(3);
    api_->VertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(RenderVertex)), reinterpret_cast<const void*>(offsetof(RenderVertex, uv)));
    api_->BindVertexArray(0);

    destination = {vao, vbo, ebo,
                   static_cast<std::uint32_t>(source.indices.size())};
    return true;
}

bool OpenGLRenderer::upload_texture(const TextureData& source, GpuTexture& destination,
                                   std::string* error) {
    if (!initialized()) { if (error) *error = "Le renderer OpenGL n'est pas initialisé."; return false; }
    if (!is_valid_texture(source)) { if (error) *error = "Texture RGBA invalide."; return false; }
    if (destination.valid()) release_texture(destination);
    GLuint texture = 0;
    api_->GenTextures(1, &texture);
    if (!texture) { if (error) *error = "Création de texture OpenGL impossible."; return false; }
    api_->BindTexture(GL_TEXTURE_2D, texture);
    api_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    api_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    api_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    api_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    api_->TexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(GL_RGBA), static_cast<GLsizei>(source.width), static_cast<GLsizei>(source.height), 0, GL_RGBA, GL_UNSIGNED_BYTE, source.rgba.data());
    destination = {texture, source.width, source.height};
    return true;
}

bool OpenGLRenderer::draw_mesh(const GpuMesh& mesh, const std::array<float, 16>& mvp) const {
    return draw_mesh(mesh, mvp, PbrMaterial{}, nullptr);
}

bool OpenGLRenderer::draw_mesh(const GpuMesh& mesh, const std::array<float, 16>& mvp,
                               const PbrMaterial& material, const GpuTexture* albedo) const {
    LightingEnvironment lighting;
    return draw_mesh(mesh, mvp, material, lighting, albedo, nullptr);
}

bool OpenGLRenderer::draw_mesh(const GpuMesh& mesh, const std::array<float, 16>& mvp,
                               const PbrMaterial& material, const LightingEnvironment& lighting,
                               const GpuTexture* albedo, const ShadowMap* shadow) const {
    if (!initialized() || !mesh.valid() || !is_valid_material(material) ||
        !is_valid_lighting(lighting) || (shadow && !is_valid_shadow_map(*shadow)) ||
        mesh.index_count > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max())) return false;
    const bool use_texture = material.use_albedo_texture && albedo && albedo->valid();
    const bool use_shadow = shadow && shadow->enabled;
    std::array<float, 16> identity{};
    identity[0]=identity[5]=identity[10]=identity[15]=1.0F;
    std::array<float, 16> directional_dirs{};
    std::array<float, 16> directional_colors{};
    std::array<float, 32> point_positions{};
    std::array<float, 32> point_colors{};
    int directional_count=0, point_count=0;
    for (const auto& light:lighting.directional_lights) if(light.enabled) {
        const int i=directional_count++;
        for(int j=0;j<3;++j) directional_dirs[i*4+j]=light.direction[j];
        directional_colors[i*4+0]=light.color[0];
        directional_colors[i*4+1]=light.color[1];
        directional_colors[i*4+2]=light.color[2];
        directional_colors[i*4+3]=light.intensity;
    }
    for (const auto& light:lighting.point_lights) if(light.enabled) {
        const int i=point_count++;
        for(int j=0;j<3;++j) point_positions[i*4+j]=light.position[j];
        point_positions[i*4+3]=light.range;
        point_colors[i*4+0]=light.color[0];
        point_colors[i*4+1]=light.color[1];
        point_colors[i*4+2]=light.color[2];
        point_colors[i*4+3]=light.intensity;
    }
    api_->UseProgram(program_);
    api_->UniformMatrix4fv(mvp_location_, 1, GL_FALSE, mvp.data());
    api_->Uniform4fv(base_color_location_, 1, material.base_color);
    api_->Uniform1f(metallic_location_, material.metallic);
    api_->Uniform1f(roughness_location_, material.roughness);
    api_->Uniform3fv(emissive_location_, 1, material.emissive);
    api_->Uniform1f(opacity_location_, material.opacity);
    api_->Uniform1i(has_texture_location_, use_texture ? 1 : 0);
    api_->Uniform1i(albedo_sampler_location_, 0);
    api_->Uniform3fv(ambient_location_, 1, lighting.ambient_color.data());
    api_->Uniform1i(directional_count_location_, directional_count);
    api_->Uniform1i(point_count_location_, point_count);
    api_->Uniform4fv(directional_direction_location_, directional_count, directional_dirs.data());
    api_->Uniform4fv(directional_color_location_, directional_count, directional_colors.data());
    api_->Uniform4fv(point_position_range_location_, point_count, point_positions.data());
    api_->Uniform4fv(point_color_intensity_location_, point_count, point_colors.data());
    api_->UniformMatrix4fv(light_mvp_location_, 1, GL_FALSE,
                           use_shadow ? shadow->light_view_projection.data() : identity.data());
    api_->Uniform1i(shadow_enabled_location_, use_shadow ? 1 : 0);
    api_->Uniform1f(shadow_bias_location_, use_shadow ? shadow->bias : 0.0015F);
    api_->Uniform1i(shadow_sampler_location_, 1);
    if (use_texture) { api_->ActiveTexture(GL_TEXTURE0); api_->BindTexture(GL_TEXTURE_2D, albedo->handle); }
    if (use_shadow) { api_->ActiveTexture(GL_TEXTURE1); api_->BindTexture(GL_TEXTURE_2D, shadow->depth_texture); }
    api_->BindVertexArray(mesh.vertex_array);
    api_->DrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.index_count), GL_UNSIGNED_INT, nullptr);
    api_->BindVertexArray(0);
    return true;
}

void OpenGLRenderer::release_texture(GpuTexture& texture) noexcept {
    if (api_ && texture.handle) api_->DeleteTextures(1, &texture.handle);
    texture = {};
}

void OpenGLRenderer::release_mesh(GpuMesh& mesh) noexcept {
    if (api_ == nullptr) {
        mesh = {};
        return;
    }
    if (mesh.index_buffer) api_->DeleteBuffers(1, &mesh.index_buffer);
    if (mesh.vertex_buffer) api_->DeleteBuffers(1, &mesh.vertex_buffer);
    if (mesh.vertex_array) api_->DeleteVertexArrays(1, &mesh.vertex_array);
    mesh = {};
}

void OpenGLRenderer::shutdown() noexcept {
    if (api_ != nullptr) {
        if (program_ != 0) api_->DeleteProgram(program_);
        delete api_;
        api_ = nullptr;
    }
    program_ = 0;
    mvp_location_ = -1;
    base_color_location_ = metallic_location_ = roughness_location_ = -1;
    emissive_location_ = opacity_location_ = has_texture_location_ = -1;
    albedo_sampler_location_ = -1;
    ambient_location_ = directional_count_location_ = point_count_location_ = -1;
    directional_direction_location_ = directional_color_location_ = -1;
    point_position_range_location_ = point_color_intensity_location_ = -1;
    light_mvp_location_ = shadow_sampler_location_ = shadow_enabled_location_ = shadow_bias_location_ = -1;
}

} // namespace mo2
