#include "renderer.h"
#include "render/shaders.h"

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
#include <GLES3/gl3.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#endif

#include <iostream>
#include <stdexcept>
#include <string>

using namespace fireflower::render;

namespace {

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
constexpr char preamble[] = "#version 300 es\nprecision highp float;\nprecision highp int;\n";
#define ENTRY(name) decltype(&gl##name) name = &gl##name
#else
constexpr char preamble[] = "#version 330 core\n";
template<class T>
T load(const char* name)
{
    auto address = SDL_GL_GetProcAddress(name);
    if (!address)
        throw std::runtime_error(std::string("Missing GL function ") + name);
    return reinterpret_cast<T>(address);
}

// Loaded once per current context. SDL supplies the GL declarations and ABI.
#define ENTRY(name) decltype(&gl##name) name = load<decltype(&gl##name)>("gl" #name)
#endif
struct Functions {
    ENTRY(GetFramebufferAttachmentParameteriv); ENTRY(GetString); ENTRY(GetIntegerv); ENTRY(GetError);
    ENTRY(CreateShader); ENTRY(ShaderSource); ENTRY(CompileShader);
    ENTRY(GetShaderiv); ENTRY(GetShaderInfoLog); ENTRY(DeleteShader);
    ENTRY(CreateProgram); ENTRY(AttachShader); ENTRY(LinkProgram);
    ENTRY(GetProgramiv); ENTRY(GetProgramInfoLog); ENTRY(DeleteProgram);
    ENTRY(UseProgram); ENTRY(GetUniformLocation); ENTRY(Uniform2f);
    ENTRY(GenVertexArrays); ENTRY(BindVertexArray); ENTRY(DeleteVertexArrays);
    ENTRY(GenBuffers); ENTRY(BindBuffer); ENTRY(BufferData); ENTRY(DeleteBuffers);
    ENTRY(EnableVertexAttribArray); ENTRY(VertexAttribPointer);
    ENTRY(VertexAttribIPointer); ENTRY(VertexAttribDivisor);
    ENTRY(Enable); ENTRY(Disable); ENTRY(BlendFunc); ENTRY(DepthMask);
    ENTRY(Viewport); ENTRY(Clear); ENTRY(ClearColor); ENTRY(DrawArraysInstanced);
    ENTRY(ReadPixels);
};
#undef ENTRY

Functions& api()
{
    static Functions functions;
    return functions;
}

void attach(GLuint program, GLenum type, const char* source)
{
    auto& gl = api();
    const GLuint shader = gl.CreateShader(type);
    const char* parts[] = {preamble, source};
    gl.ShaderSource(shader, 2, parts, nullptr);
    gl.CompileShader(shader);
    GLint compiled = 0;
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[4096]{};
        gl.GetShaderInfoLog(shader, sizeof(log), nullptr, log);
        gl.DeleteShader(shader);
        throw std::runtime_error(log);
    }
    gl.AttachShader(program, shader);
    gl.DeleteShader(shader);
}

} // namespace

Renderer::Renderer()
{
    auto& gl = api();
#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
    GLint major = 0, minor = 0, profile = 0;
    gl.GetIntegerv(GL_MAJOR_VERSION, &major);
    gl.GetIntegerv(GL_MINOR_VERSION, &minor);
    gl.GetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
    if (major*10 + minor < 33 || !(profile & GL_CONTEXT_CORE_PROFILE_BIT))
        throw std::runtime_error("OpenGL 3.3 core or newer required");
    std::cout << gl.GetString(GL_VERSION) << " / " << gl.GetString(GL_RENDERER)
              << " / GLSL " << gl.GetString(GL_SHADING_LANGUAGE_VERSION) << '\n';
    GLint encoding = 0;
    gl.GetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_BACK_LEFT,
        GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING, &encoding);
    gl.Disable(GL_FRAMEBUFFER_SRGB);
    std::cout << "Back buffer " << (encoding == GL_SRGB ? "sRGB" : "linear")
              << ", sRGB conversion disabled\n";
#endif
    program_ = gl.CreateProgram();
    try {
        attach(program_, GL_VERTEX_SHADER, vertex_shader);
        attach(program_, GL_FRAGMENT_SHADER, fragment_shader);
        gl.LinkProgram(program_);
        GLint linked = 0;
        gl.GetProgramiv(program_, GL_LINK_STATUS, &linked);
        if (!linked) {
            char log[4096]{};
            gl.GetProgramInfoLog(program_, sizeof(log), nullptr, log);
            throw std::runtime_error(log);
        }
    } catch (...) {
        gl.DeleteProgram(program_);
        throw;
    }
    gl.UseProgram(program_);
    extent_ = gl.GetUniformLocation(program_, "extent");
    gl.GenVertexArrays(1, &vao_);
    gl.BindVertexArray(vao_);
    gl.GenBuffers(1, &buffer_);
    gl.BindBuffer(GL_ARRAY_BUFFER, buffer_);
    static_assert(sizeof(Instance) == 64 && offsetof(Instance, layers) == 56);
    const std::size_t offsets[] = {0, offsetof(Instance, axis_x), offsetof(Instance, red),
                                   offsetof(Instance, halo_radius), offsetof(Instance, layers)};
    for (GLuint i = 0; i < 5; ++i) {
        const auto offset = reinterpret_cast<const void*>(offsets[i]);
        gl.EnableVertexAttribArray(i);
        if (i == 4)
            gl.VertexAttribIPointer(i, 2, GL_UNSIGNED_INT, sizeof(Instance), offset);
        else
            gl.VertexAttribPointer(i, i == 3 ? 2 : 4, GL_FLOAT, GL_FALSE, sizeof(Instance), offset);
        gl.VertexAttribDivisor(i, 1);
    }
    gl.Disable(GL_DEPTH_TEST);
    gl.DepthMask(GL_FALSE);
    gl.Disable(GL_CULL_FACE);
    gl.Enable(GL_BLEND);
    gl.BlendFunc(GL_ONE, GL_ONE);
    gl.ClearColor(0,0,0,1);
}

Renderer::~Renderer()
{
    if (!program_)
        return;
    auto& gl = api();
    gl.DeleteBuffers(1, &buffer_);
    gl.DeleteVertexArrays(1, &vao_);
    gl.UseProgram(0);
    gl.DeleteProgram(program_);
}

int Renderer::draw(const View& view, const std::vector<Instance>& lights, int width, int height,
                   fireflower::Detail detail, bool ghosts)
{
    auto& gl = api();
    gl.Viewport(0, 0, width, height);
    gl.Clear(GL_COLOR_BUFFER_BIT);
    if (lights.empty())
        return 0;
    gl.Uniform2f(extent_, float(view.half_width), float(view.half_height));
    gl.BufferData(GL_ARRAY_BUFFER, lights.size()*sizeof(Instance), lights.data(), GL_STREAM_DRAW);
    gl.DrawArraysInstanced(GL_TRIANGLES, 0, 24, GLsizei(lights.size()));
    if (!ghosts || detail == fireflower::Detail::low)
        return 1;
    sources_.clear();
    for (const auto& light : lights)
        if (ghost_source(view, light))
            sources_.push_back(light);
    if (sources_.empty())
        return 1;

    // One instance per source, ten screen-space quads after the four light layers.
    gl.BufferData(GL_ARRAY_BUFFER, sources_.size()*sizeof(Instance), sources_.data(), GL_STREAM_DRAW);
    gl.DrawArraysInstanced(GL_TRIANGLES, 24, 60, GLsizei(sources_.size()));
    return 2;
}

// Test-only readback before swap.
std::vector<unsigned char> Renderer::read_pixels(int width, int height) const
{
    auto& gl = api();
    std::vector<unsigned char> pixels(std::size_t(width)*height*4);
    gl.ReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    if (gl.GetError() != GL_NO_ERROR)
        throw std::runtime_error("OpenGL readback error");
    return pixels;
}

std::uint64_t Renderer::checksum(int width, int height) const
{
    const auto pixels = read_pixels(width, height);
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < pixels.size(); ++i)
        if (i%4 != 3)
            sum = sum*131 + pixels[i];
    return sum;
}
