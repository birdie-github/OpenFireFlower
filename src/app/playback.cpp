#include "playback.h"

#include <algorithm>
#include <cmath>

namespace fireflower {

void Playback::toggle_low()
{
    detail_ = detail_ == Detail::low ? Detail::medium : Detail::low;
    restart(scene_);
}

void Playback::restart(int scene)
{
    scene_ = scene;
    ticks_ = camera_ = dropped_ = 0;
    fraction_ = 0;
    paused = hold = false;
    show_.reset();
    fixture_.reset();
    if (scene == 0)
        show_.emplace(seed_, detail_);
    else {
        fixture_.emplace(seed_);
        launch();
    }
}

void Playback::launch()
{
    Recipe r;
    r.density = settings(detail_).density;
    r.primary_color = {0.3, 0.65, 1};
    r.fixed_shape = Band{};
    if (scene_ == 2)
        r.fixed_shape = Band::ring();
    if (scene_ == 3)
        r.fixed_shape = Band::polar(pi/3, 0.12);
    if (scene_ == 4) {
        r.fixed_shape.reset();
        r.carriers = true;
        r.primary = 12;
        r.companion = 40;
        r.companion_color = {1, 0.4, 0.2};
        r.trail = Trail::standard;
    }
    if (scene_ == 5)
        r.trail = Trail::long_glitter;
    if (scene_ == 6)
        r.comet = true;
    fixture_->launch({}, {0,15,0}, r);
}

void Playback::advance(double seconds)
{
    if (paused || seconds <= 0)
        return;
    fraction_ += seconds*ticks_per_second;
    const auto due = std::uint64_t(std::floor(fraction_));
    fraction_ -= due;
    const auto steps = std::min<std::uint64_t>(due, 6);
    dropped_ += due-steps;
    for (std::uint64_t i = 0; i < steps; ++i) {
        ++ticks_;
        if (!hold)
            ++camera_;
        if (show_)
            show_->tick();
        else {
            fixture_->tick();
            if (fixture_->particles().empty())
                launch();
        }
    }
}

render::View Playback::frame(double aspect, std::vector<render::Instance>& lights) const
{
    const auto view = render::orbit(double(camera_)/ticks_per_second, aspect);
    const Simulation& sim = show_ ? show_->simulation() : *fixture_;
    render::prepare(view, detail_, sim.particles(), lights, fraction_);
    return view;
}

} // namespace fireflower
