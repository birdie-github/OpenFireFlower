#include "app/playback.h"
#include "render/renderer.h"
#include "graphics.h"
#include <SDL3/SDL_opengl.h>

#include <string_view>
#include <stdexcept>
#include <chrono>
#include <iostream>

using namespace fireflower;
using Clock = std::chrono::steady_clock;

double ms(Clock::time_point a, Clock::time_point b)
{
    return std::chrono::duration<double, std::milli>(b-a).count();
}

// Offscreen swaps can be no-ops. Submit queued draws without waiting for completion.
void present(SDL_Window* window)
{
    using Flush = void (APIENTRY *)();
    static auto flush = reinterpret_cast<Flush>(SDL_GL_GetProcAddress("glFlush"));
    if (!flush)
        throw std::runtime_error(SDL_GetError());
    flush();
    if (!SDL_GL_SwapWindow(window))
        throw std::runtime_error(SDL_GetError());
}

void measure(SDL_Window* window)
{
    Renderer renderer;
    Playback player(2027);
    std::vector<render::Instance> lights;
    SDL_GL_SetSwapInterval(0);
    std::cout << "case,tick,frame,sim,prepare,submit,swap,live,visible,skipped,dropped,calls\n";
    auto previous = Clock::now();
    const auto start = previous;
    while (ms(start, previous) < 70000) {
        SDL_PumpEvents();
        auto a = Clock::now();
        player.advance(ms(previous,a)/1000);
        previous = a;
        auto b = Clock::now();
        auto view = player.frame(16./9, lights);
        auto c = Clock::now();
        int calls = renderer.draw(view, lights, 1920, 1080, player.detail(), true);
        auto d = Clock::now();
        present(window);
        auto e = Clock::now();
        if (ms(start,a) >= 10000)
            std::cout << "show," << player.elapsed() << ',' << ms(a,e) << ',' << ms(a,b)
                      << ',' << ms(b,c) << ',' << ms(c,d) << ',' << ms(d,e) << ','
                      << player.simulation().particles().size() << ',' << lights.size() << ','
                      << player.simulation().dropped() << ',' << player.dropped() << ',' << calls << '\n';
    }
}

// Synthetic view-space fixtures isolate fill from simulation and culling.
void sweep(SDL_Window* window)
{
    Renderer renderer;
    const auto view = render::orbit(0,16./9);
    std::cout << "case,height,count,frame_ms\n";
    auto run = [&](const char* name, int height, const std::vector<render::Instance>& lights) {
        for (int i = -10; i < 40; ++i) {
            SDL_PumpEvents();
            auto a = Clock::now();
            renderer.draw(view, lights, height*16/9, height, Detail::medium, false);
            present(window);
            double elapsed = ms(a,Clock::now());
            if (i >= 0)
                std::cout << name << ',' << height << ',' << lights.size() << ',' << elapsed << '\n';
        }
    };
    for (int count : {1000,10000,38000}) {
        std::vector<render::Instance> lights;
        for (int i = 0; i < count; ++i) {
            // Permute the grid so even short prefixes span the viewport.
            int cell = (i*7919)%38000;
            float x = float((cell%200-99.5)*view.half_width*0.1);
            float y = float((cell/200-94.5)*view.half_height*20/190);
            lights.push_back({x,y,10,.03f,0,1,1,1,1,.5f,.2f,0,0,0,1,render::Mask::spark});
        }
        for (int h : {540,1080})
            run("motes",h,lights);
        if (count == 38000) {
            for (auto& light : lights)
                light.x = light.y = 0;
            run("overlap",1080,lights);
        }
    }
    std::vector<render::Instance> heads(8,{0,0,2,.05f,0,1,1,1,1,1,1,0,.85f,.2f,3,render::Mask::spark});
    run("heads",1080,heads);
    for (auto& head : heads)
        head.layers = 4;
    run("halos",1080,heads);
}

int main(int argc, char** argv)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;
    requestGraphicsContext();
    auto window = SDL_CreateWindow("Performance review",1920,1080,SDL_WINDOW_OPENGL);
    auto context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context) {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--sweep")
        sweep(window);
    else
        measure(window);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
