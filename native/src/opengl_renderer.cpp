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
uniform mat4 uMvp;
out vec4 vertexColor;
void main() {
    gl_Position = uMvp * vec4(aPosition, 1.0);
    vertexColor = aColor;
}
)GLSL";

const char* fragment_shader_source = R"GLSL(
#version 330 core
in vec4 vertexColor;
out vec4 fragmentColor;
void main() {
    fragmentColor = vertexColor;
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
    if (mvp_location_ < 0) {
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
    api_->BindVertexArray(0);

    destination = {vao, vbo, ebo,
                   static_cast<std::uint32_t>(source.indices.size())};
    return true;
}

bool OpenGLRenderer::draw_mesh(const GpuMesh& mesh,
                               const std::array<float, 16>& mvp) const {
    if (!initialized() || !mesh.valid() ||
        mesh.index_count > static_cast<std::uint32_t>(
            std::numeric_limits<GLsizei>::max())) {
        return false;
    }
    api_->UseProgram(program_);
    api_->UniformMatrix4fv(mvp_location_, 1, GL_FALSE, mvp.data());
    api_->BindVertexArray(mesh.vertex_array);
    api_->DrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.index_count),
                       GL_UNSIGNED_INT, nullptr);
    api_->BindVertexArray(0);
    return true;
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
}

} // namespace mo2
