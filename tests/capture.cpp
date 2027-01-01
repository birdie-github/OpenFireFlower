// Calibration helper. Read fixed-tick requests and emit raw bottom-up RGBA files.
#include "app/playback.h"
#include "render/renderer.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace fireflower;

int main(int, char**)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        throw std::runtime_error(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    // All captures use the lower left of this fixed-size drawable.
    auto window = SDL_CreateWindow("OpenFireFlower calibration", 960, 960, SDL_WINDOW_OPENGL);
    auto context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context)
        throw std::runtime_error(SDL_GetError());
    {
        Renderer renderer;
        int w, h;
        if (!SDL_GetWindowSizeInPixels(window, &w, &h))
            throw std::runtime_error(SDL_GetError());
        int width, height, scene, tick, low, ghosts;
        int index = 0;
        while (std::cin >> width >> height >> scene >> tick >> low >> ghosts) {
            if (width < 1 || height < 1 || width > w || height > h || tick < 0 || tick > 3600)
                throw std::runtime_error("Invalid capture request or drawable too small");
            Playback player(2027);
            if (low)
                player.toggle_low();
            player.restart(scene);
            for (int i = 0; i < tick; ++i)
                player.advance(1.0/60);
            std::vector<render::Instance> lights;
            auto view = player.frame(double(width)/height, lights);
            renderer.draw(view, lights, width, height, player.detail(), ghosts);
            const auto pixels = renderer.read_pixels(width, height);
            std::ofstream file(std::to_string(index++) + ".rgba", std::ios::binary);
            if (!file.write(reinterpret_cast<const char*>(pixels.data()), pixels.size()))
                throw std::runtime_error("Cannot write capture");
        }
    }
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
