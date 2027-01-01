#include "app/playback.h"
#include "render/renderer.h"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <cstdio>
#include <stdexcept>

namespace {
fireflower::Playback player(2027);
std::optional<Renderer> renderer;
std::vector<fireflower::render::Instance> lights;
EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context = 0;
}

extern "C" {

EMSCRIPTEN_KEEPALIVE int initialize()
{
    if (!context) {
        EmscriptenWebGLContextAttributes options;
        emscripten_webgl_init_context_attributes(&options);
        options.majorVersion = 2;
        options.alpha = options.depth = options.antialias = false;
        context = emscripten_webgl_create_context("#sky", &options);
    }
    if (context <= 0 || emscripten_webgl_make_context_current(context) != EMSCRIPTEN_RESULT_SUCCESS)
        return 0;
    try {
        renderer.emplace();
        return 1;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 0;
    }
}

EMSCRIPTEN_KEEPALIVE void release_graphics()
{
    renderer.reset();
}

EMSCRIPTEN_KEEPALIVE void restart(int scene)
{
    player.restart(scene);
}

EMSCRIPTEN_KEEPALIVE void toggle_low()
{
    player.toggle_low();
}

EMSCRIPTEN_KEEPALIVE void frame(double seconds, int width, int height, int hold, int ghosts)
{
    if (!renderer || width <= 0 || height <= 0)
        return;
    player.hold = hold;
    player.advance(seconds);
    const auto view = player.frame(double(width)/height, lights);
    renderer->draw(view, lights, width, height, player.detail(), ghosts);
}

}
