#include "show.h"

#include <cmath>

namespace fireflower {

Settings settings(Detail detail)
{
    switch (detail) {
    case Detail::low: return {10, 2, 1};
    case Detail::high: return {20, 3, 1};
    case Detail::maximum: return {20, 6, 0.8};
    default: return {10, 3, 1};
    }
}

double threshold(double seconds, double phase, Detail detail)
{
    return (20 + 10*std::sin(phase + 0.1*seconds)) / settings(detail).divisor;
}

Counts counts(const Recipe& r)
{
    const int weight = r.carriers ? 0 : 1 + 5*r.dense + (r.density == 6);
    const int divisor = r.trail == Trail::off ? 2 : r.trail == Trail::close ? 18 : 6;
    return {1 + (100*weight + 2)*r.density/divisor,
            (100*(weight + !r.carriers) + 15)*r.density/divisor};
}

int Counts::sample(double fraction) const
{
    return low + int(fraction * (high-low));
}

Launch choose(int selector, Detail detail, Sampler& rng, Choices c)
{
    Launch launch{};
    launch.overridden = c.override_draw < 0.05;
    const bool mixed = launch.overridden || selector >= 5;
    Recipe& r = launch.recipe;
    r.density = settings(detail).density;
    bool streaming = false;
    if (mixed) {
        r.carriers = c.carrier < 0.4;
        launch.companion_enabled = c.companion < 0.8;
        r.dense = !r.carriers && c.dense < 0.1;
        streaming = !r.dense && c.trails < 0.33;
        r.pulse = !streaming && c.pulse < 0.7;
    } else {
        r.carriers = selector == 1 || selector == 3 || (selector == 4 && c.carrier < 0.2);
        launch.companion_enabled = c.companion < (selector == 4 ? 0.4 : 0.6);
        r.dense = selector == 0 && c.dense < 0.1;
        streaming = selector >= 2;
        r.pulse = selector == 0 || (selector == 1 && c.pulse < 0.5);
    }

    if (streaming) {
        if (mixed ? c.slow < 0.3 : selector == 4)
            r.trail = Trail::long_glitter;
        else if (launch.overridden && c.comet < 0.02)
            r.comet = true;
        else if (c.accelerated < (mixed ? 0.3 : 0.2))
            r.trail = Trail::accelerated;
        else
            r.trail = c.close < 0.5 ? Trail::close : Trail::standard;
    }
    auto rgb = [&]() -> Vec3 { return {rng.uniform(0,1), rng.uniform(0,1), rng.uniform(0,1)}; };
    r.primary_color = rgb();
    if (r.comet) {
        r.carriers = launch.companion_enabled = false;
        r.primary = 0;
        launch.position = {rng.uniform(-10,10), 0, rng.uniform(-10,10)};
        launch.velocity = {rng.uniform(-15,15), rng.uniform(10,30), rng.uniform(-15,15)};
        return launch;
    }

    r.glitter = r.trail == Trail::long_glitter || c.glitter < 0.1;
    const Counts span = counts(r);
    r.primary = span.sample(rng.uniform(0,1));
    if (launch.companion_enabled) {
        const int half = span.sample(rng.uniform(0,1)) / 2;
        r.companion = half + int(rng.uniform(0,50));
        r.companion_color = rgb();
    }
    launch.position = {rng.uniform(-8,8), 0, rng.uniform(-3,3)};
    launch.velocity = {rng.uniform(-5,5), rng.uniform(10,20), rng.uniform(-5,5)};
    return launch;
}

Launch sample_launch(int selector, Detail detail, Sampler& rng)
{
    auto draw = [&] { return rng.uniform(0,1); };
    return choose(selector, detail, rng, {draw(), draw(), draw(), draw(), draw(), draw(),
                                          draw(), draw(), draw(), draw(), draw()});
}

Show::Show(std::uint32_t seed, Detail detail, int capacity, std::optional<double> initial_phase)
    : detail_(detail), timing_(seed), recipes_(seed ^ 0xa511e9b3u),
      simulation_(seed ^ 0x63d83595u, capacity), phase_(initial_phase.value_or(timing_.uniform(0, 2*pi)))
{
}

std::optional<Launch> Show::tick()
{
    ++elapsed_;
    if (elapsed_ == next_epoch_) {
        selector_ = int(timing_.uniform(0,7));
        next_epoch_ += std::uint64_t(std::ceil(timing_.uniform(15,25)*ticks_per_second));
    }
    // Tenths of a tick preserve strict equality at the launch boundary.
    credit_ += slow_ ? 3 : 10;
    std::optional<Launch> launch;
    if (credit_ / (10.0*ticks_per_second) >
        threshold(double(elapsed_)/ticks_per_second, phase_, detail_)) {
        launch = sample_launch(selector_, detail_, recipes_);
        slow_ = launch->recipe.trail == Trail::long_glitter;
        credit_ = 0;
    }
    simulation_.tick();
    if (launch)
        simulation_.launch(launch->position, launch->velocity, launch->recipe);
    return launch;
}

} // namespace fireflower
