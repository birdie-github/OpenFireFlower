#include "core/show.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <tuple>

using namespace fireflower;

namespace {

void check(bool ok, const char* message)
{
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

void boundaries()
{
    check(settings(Detail::low).density == 2 && settings(Detail::maximum).sprite_scale == 0.8,
          "Detail settings");
    check(threshold(0, 0, Detail::medium) == 2 && threshold(5*pi, 0, Detail::low) == 3
          && threshold(15*pi, 0, Detail::high) == 0.5
          && threshold(0, pi/2, Detail::maximum) == 1.5, "Launch wave");

    Sampler rng(10);
    Choices c{0.05, 0.4, 0.6, 0.1, 0.33, 0.3, 0.2, 0.5, 0.5, 0.1, 0.02};
    auto draw = [&](int selector) { return choose(selector, Detail::medium, rng, c); };
    const auto direct = draw(0);
    check(!direct.overridden && !direct.companion_enabled && !direct.recipe.dense
          && direct.recipe.pulse && !direct.recipe.glitter, "Direct cutoffs");
    check(!draw(1).recipe.pulse && draw(2).recipe.trail == Trail::standard, "Family cutoffs");
    check(draw(4).recipe.trail == Trail::long_glitter && draw(6).recipe.trail == Trail::off,
          "Mixed cutoff");
    c.override_draw = 0.049;
    c.trails = 0.32;
    check(draw(4).recipe.trail == Trail::accelerated && !draw(4).recipe.carriers,
          "Override must replace selector");
    c.dense = 0;
    check(draw(5).recipe.dense && draw(5).recipe.trail == Trail::off, "Dense exclusion");
    c.carrier = 0.39;
    c.accelerated = 0.3;
    c.close = 0.49;
    const Recipe carrier = draw(3).recipe;
    check(carrier.trail == Trail::close && carrier.carriers && !carrier.dense &&
          counts(carrier).sample(0.9) == 1, "Close carrier count");
    c.comet = 0;
    c.slow = 0.29;
    check(!draw(2).recipe.comet, "Long glitter comet exclusion");
    c.slow = 0.3;
    c.override_draw = 0.05;
    check(!draw(6).recipe.comet, "Comet requires override");
    c.close = 0.5;
    const Recipe maximum = choose(2, Detail::maximum, rng, c).recipe;
    check(counts(maximum).low == 203 && counts(maximum).high == 315, "Maximum streaming count");
}

void comet()
{
    Sampler rng(7);
    Choices c{};
    c.slow = 0.5;
    const Launch l = choose(0, Detail::medium, rng, c);
    check(l.recipe.comet && l.overridden && !l.recipe.carriers && !l.companion_enabled,
          "Forced comet");
    Simulation sim(4);
    sim.launch(l.position, l.velocity, l.recipe);
    sim.tick();
    check(sim.particles().size() == 1 &&
          std::abs(sim.particles()[0].velocity.y - (l.velocity.y-0.1)*0.985) < 1e-8,
          "Comet gravity or first delay");
    int sprays = 0;
    for (int t = 2; t <= 250; ++t) {
        sim.tick();
        int heads = 0, stars = 0, embers = 0, life = 0;
        for (const Particle& p : sim.particles()) {
            check(p.kind == Kind::comet || p.kind == Kind::spray || p.kind == Kind::ember,
                  "Unexpected comet descendant");
            heads += p.kind == Kind::comet;
            if (p.age != 0)
                continue;
            if (p.kind == Kind::spray) {
                ++stars;
                if (!life)
                    life = p.lifetime;
                check(p.size == 0.8 && life == p.lifetime && life >= 12 && life <= 90 &&
                      std::isfinite(p.rgb().x), "Spray lifetime or color");
                if (t == 2)
                    check(std::abs(p.position.y - l.velocity.y/60 -
                          0.2*(l.velocity.y-0.1)*0.985/60) < 1e-8, "Spray position");
            }
            embers += p.kind == Kind::ember;
        }
        check(heads == (t < 150) && stars == embers && stars < 27, "Comet expiry or count");
        sprays += stars > 0;
    }
    check(sprays > 100 && sim.particles().empty(), "Spray chain and full drain");
}

using Entry = std::tuple<int,int,int,int,bool,bool,bool,bool,Trail,double,double,double>;
std::vector<Entry> replay(int hz, int capacity)
{
    Show show(2027, Detail::medium, capacity);
    std::vector<Entry> log;
    int accumulator = 0;
    for (int frame = 0; frame < 40*hz; ++frame) {
        accumulator += ticks_per_second;
        while (accumulator >= hz) {
            accumulator -= hz;
            if (auto l = show.tick()) {
                const auto& r = l->recipe;
                log.emplace_back(int(show.elapsed()), show.selector(), r.primary, r.companion,
                                 r.carriers, r.pulse, r.glitter, r.comet, r.trail,
                                 l->position.x, l->velocity.y, r.primary_color.z);
            }
        }
    }
    check(show.elapsed() == 2400 && !log.empty(), "Replay duration");
    if (capacity <= 8)
        check(show.simulation().dropped() > 0, "No saturation");
    return log;
}

void timing()
{
    // At tick 90 credit and threshold both equal 1.5.
    Show boundary(123, Detail::high, 0, pi/2 - 0.15);
    for (int i = 0; i < 90; ++i)
        check(!boundary.tick(), "Launched at or below threshold");
    check(boundary.tick().has_value(), "Missed strict crossing");

    Show show(123, Detail::high, 0);
    check(show.phase() != Show(124).phase() && show.phase() > 0 && show.phase() < 2*pi,
          "Random startup phase");
    check(show.selector() == 6 && show.next_epoch() == 600, "Initial epoch");
    int credit = 0;
    bool slow = false;
    int slowed = 0;
    for (int tick = 1; tick <= 36000; ++tick) {
        const auto deadline = show.next_epoch();
        const int previous = show.selector();
        const auto launch = show.tick();
        if (show.elapsed() == deadline) {
            const auto length = show.next_epoch() - deadline;
            check(length >= 900 && length <= 1500 && show.selector() >= 0 &&
                  show.selector() <= 6, "Selector renewal");
        } else {
            check(show.selector() == previous && show.next_epoch() == deadline, "Epoch drift");
        }
        credit += slow ? 3 : 10;
        const double wave = (20 + 10*std::sin(show.phase() + tick/600.0))/20;
        check(bool(launch) == (credit/600.0 > wave), "Incorrect launch tick");
        if (launch) {
            credit = 0;
            slow = launch->recipe.trail == Trail::long_glitter;
            slowed += slow;
        }
    }
    check(slowed > 0, "Slow interval not exercised");
}

} // namespace

int main()
{
    boundaries();
    comet();
    timing();
    const auto baseline = replay(60, Simulation::limit);
    check(baseline == replay(30, 8) && baseline == replay(144, 0), "Launch replay diverged");
}
