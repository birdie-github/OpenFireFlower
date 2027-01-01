#include "app/playback.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace fireflower;

namespace {

void require(bool ok, const char* message)
{
    if (!ok)
        throw std::runtime_error(message);
}

bool handle(SDL_Window* window, Playback& player, const SDL_Event& event)
{
    if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        return false;
    if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat)
        return true;
    const auto key = event.key.key;
    if (key == SDLK_ESCAPE)
        return false;
    if (key == SDLK_F || key == SDLK_F11) {
        const bool fullscreen = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
        if (!SDL_SetWindowFullscreen(window, !fullscreen))
            std::cerr << "Fullscreen switch failed: " << SDL_GetError() << '\n';
    }
    if (key == SDLK_SPACE)
        player.paused = !player.paused;
    if (key == SDLK_C)
        player.hold = !player.hold;
    if (key == SDLK_G)
        player.ghosts = !player.ghosts;
    if (key == SDLK_L)
        player.toggle_low();
    if (key == SDLK_R)
        player.restart(player.scene());
    if (key >= SDLK_0 && key <= SDLK_6)
        player.restart(int(key-SDLK_0));
    return true;
}

void smoke(SDL_Window* window, Renderer& renderer, Playback& player)
{
    std::vector<render::Instance> lights;
    auto key = [&](SDL_Keycode code) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = code;
        handle(window, player, event);
    };
    auto sample = [&](int scene) {
        for (int i = 0; i < (scene == 6 ? 100 : scene ? 190 : 300); ++i)
            player.advance(1.0/60);
        int w, h;
        require(SDL_GetWindowSizeInPixels(window, &w, &h) && w > 0 && h > 0, "Invalid dimensions");
        auto view = player.frame(double(w)/h, lights);
        require(renderer.draw(view, lights, w, h, player.detail(), player.ghosts) > 0, "Empty scene");
        auto hash = renderer.checksum(w, h);
        require(hash != 0, "Black scene");
        SDL_GL_SwapWindow(window);
        return hash;
    };
    for (int scene = 0; scene <= 6; ++scene) {
        key(SDLK_0 + scene);
        const auto hash = sample(scene);
        key(SDLK_R);
        require(sample(scene) == hash, "Replay mismatch");
        std::cout << "Scene " << scene << " visible " << lights.size() << " checksum " << hash << '\n';
    }
    key(SDLK_1);
    for (int i = 0; i < 150; ++i)
        player.advance(1.0/60);
    {
        int w, h;
        require(SDL_GetWindowSizeInPixels(window, &w, &h), "No drawable");
        auto view = player.frame(double(w)/h, lights);
        require(renderer.draw(view, lights, w, h, player.detail(), player.ghosts) == 2, "Missing ghosts");
        const auto with = renderer.checksum(w, h);
        key(SDLK_G);
        require(renderer.draw(view, lights, w, h, player.detail(), player.ghosts) == 1, "Ghost toggle");
        const auto without = renderer.checksum(w, h);
        require(with != without, "Ghost pass invisible");
        key(SDLK_G);
        key(SDLK_L);
        require(renderer.draw(view, lights, w, h, player.detail(), player.ghosts) == 1 &&
                renderer.checksum(w, h) == without, "Low detail ghosts");
        key(SDLK_L);
    }
    key(SDLK_SPACE);
    const auto before = player.elapsed();
    player.advance(1);
    require(player.elapsed() == before, "Pause failed");
    key(SDLK_SPACE);
    key(SDLK_C);
    const auto eye = player.frame(1, lights).eye;
    player.advance(1);
    require(player.frame(1, lights).eye.x == eye.x && player.elapsed() == before+6 &&
            player.dropped() == 54, "Camera hold or step cap failed");
    require(SDL_SetWindowSize(window, 360, 640), "Resize failed");
    SDL_SyncWindow(window);
    key(SDLK_1);
    sample(1);
    int w, h;
    require(SDL_GetWindowSizeInPixels(window, &w, &h) && h > w, "Expected portrait");
    auto view = player.frame(double(w)/h, lights);
    for (int n : {1, 1000, Simulation::limit}) {
        const auto first = lights.front();
        lights.resize(n, first);
        require(renderer.draw(view, lights, w, h, player.detail(), player.ghosts) == 1, "Draw count changed");
        require(renderer.checksum(w, h) != 0, "Black batch");
        std::cout << n << " instances, one draw\n";
    }
    SDL_Event close{};
    close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    require(!handle(window, player, close), "Close failed");
}

void run(SDL_Window* window, bool test, std::uint32_t seed)
{
    std::cout << SDL_GetCurrentVideoDriver() << " display scale "
              << SDL_GetWindowDisplayScale(window) << std::endl;
    Renderer renderer;
    Playback player(seed);
    if (test) {
        smoke(window, renderer, player);
        return;
    }
    const bool vsync = SDL_GL_SetSwapInterval(1);
    std::vector<render::Instance> lights;
    auto last = SDL_GetTicksNS();
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (!handle(window, player, event))
                return;
            if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_WINDOW_RESTORED ||
                event.type == SDL_EVENT_WINDOW_SHOWN)
                last = SDL_GetTicksNS();
        }
        int w, h;
        if (!SDL_GetWindowSizeInPixels(window, &w, &h))
            throw std::runtime_error(SDL_GetError());
        const auto flags = SDL_GetWindowFlags(window);
        if (w <= 0 || h <= 0 || (flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED))) {
            if (SDL_WaitEvent(&event) && !handle(window, player, event))
                return;
            last = SDL_GetTicksNS();
            continue;
        }
        const auto now = SDL_GetTicksNS();
        player.advance(double(now-last)*1e-9);
        last = now;
        auto view = player.frame(double(w)/h, lights);
        renderer.draw(view, lights, w, h, player.detail(), player.ghosts);
        if (!SDL_GL_SwapWindow(window))
            throw std::runtime_error(SDL_GetError());
        if (player.paused) {
            if (SDL_WaitEvent(&event) && !handle(window, player, event))
                return;
            last = SDL_GetTicksNS();
        } else if (!vsync) {
            SDL_Delay(8);
        }
    }
}

} // namespace

int main(int argc, char** argv)
{
    const bool test = argc == 2 && std::string_view(argv[1]) == "--smoke";
    std::uint32_t seed = 2027;
    bool fullscreen = false;
    bool have_seed = false;
    for (int i = 1; !test && i < argc; ++i) {
        const std::string_view value(argv[i]);
        if (value == "--fullscreen" && !fullscreen) {
            fullscreen = true;
            continue;
        }
        const auto end = value.data() + value.size();
        auto parsed = std::from_chars(value.data(), end, seed);
        if (have_seed || parsed.ec != std::errc{} || parsed.ptr != end) {
            std::cerr << "Usage: openfireflower [--fullscreen] [unsigned-seed] or openfireflower --smoke\n";
            return 1;
        }
        have_seed = true;
    }
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    int result = 0;
    try {
        if (!SDL_Init(SDL_INIT_VIDEO))
            throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        window = SDL_CreateWindow("OpenFireFlower", 960, 720,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        if (!window || !(context = SDL_GL_CreateContext(window)))
            throw std::runtime_error(SDL_GetError());
        if (fullscreen && !SDL_SetWindowFullscreen(window, true))
            throw std::runtime_error(SDL_GetError());
        run(window, test, seed);
    } catch (const std::exception& error) {
        std::cerr << "OpenFireFlower: " << error.what() << '\n';
        result = 1;
    }
    if (context)
        SDL_GL_DestroyContext(context);
    if (window)
        SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
