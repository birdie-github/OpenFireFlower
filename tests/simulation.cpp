#include "core/simulation.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace fireflower;

namespace {

void check(bool ok, const char* message)
{
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

bool near(double a, double b)
{
    return std::abs(a-b) < 1e-8;
}

int count(const Simulation& sim, Kind kind)
{
    return int(std::count_if(sim.particles().begin(), sim.particles().end(),
                             [kind](const Particle& p) { return p.kind == kind; }));
}

void run(Simulation& sim, int n)
{
    while (n-- > 0)
        sim.tick();
}

void trails()
{
    Emitter timer{0.010, 0.020};
    const auto events = timer.consume(0.055);
    check(events.count == 3 && near(timer.remaining, 0.015), "Missed deposits");
    for (int i = 0; i < 3; ++i)
        check(near((events.first + i*events.spacing)/0.055, (10+20*i)/55.0), "Spacing");
    check(Emitter{}.consume(1).count == 0, "Disabled emitter");

    Simulation sim(17);
    Recipe r;
    r.trail = Trail::close;
    r.density = 6;
    r.primary = 12;
    sim.launch({}, {60, 15, 0}, r);
    sim.tick();
    check(sim.particles().size() == 1, "Launch delay");
    sim.tick();
    check(count(sim, Kind::mote) == 5, "Inclusive tick boundary");
    for (int i = 1; i <= 5; ++i) {
        const auto& p = sim.particles()[i];
        check(p.age == 0 && near(p.position.x, 1 + i*0.2*0.985), "Segment placement");
        check(p.lifetime == int(std::ceil(99*(1-0.8*(1+i*0.2)/150))), "Mote lifetime");
        check(p.size >= 0.56 && p.size < 1.68 && p.glitter_phase < 0, "Launch mote");
    }
    const Particle first = sim.particles()[1];
    run(sim, 60);
    const Particle moved = sim.particles()[1];
    check(moved.age == 60 && near(moved.position.x, first.position.x + first.velocity.x)
          && near(moved.position.y, first.position.y + first.velocity.y)
          && near(moved.position.z, first.position.z + first.velocity.z), "Undamped drift");
    run(sim, 88);
    check(count(sim, Kind::shell) == 0 && count(sim, Kind::star) == 12, "Shell expiry");
    bool final_deposit = false;
    for (const auto& p : sim.particles()) {
        if (p.kind == Kind::star)
            check(near(p.emitter.spacing, 1.0/75) && p.emitter.remaining >= 0.1,
                  "Star spacing");
        if (p.kind == Kind::mote && p.age == 0 && std::abs(p.position.y - 13.293636) < 1e-5)
            final_deposit = true;
    }
    check(final_deposit, "Missing final deposit");
    run(sim, 500);
    check(sim.particles().empty(), "Trails failed to drain");
}

void generations()
{
    Simulation sim(19);
    Recipe r;
    r.primary = 12;
    r.companion = 7;
    r.carriers = true;
    r.fixed_children = 3;
    sim.launch({}, {0, 15, 0}, r);
    run(sim, 150);
    check(count(sim, Kind::carrier) == 12 && count(sim, Kind::star) == 7 &&
          count(sim, Kind::ember) == 12 && count(sim, Kind::flash) == 1, "Burst counts");
    int deadlines[121]{};
    for (const auto& p : sim.particles()) {
        check(p.age == 0 && std::abs(p.position.y-13.293636) < 1e-5, "Birth state");
        if (p.kind == Kind::carrier) {
            check(p.lifetime > 0 && p.lifetime <= 120, "Fuse range");
            ++deadlines[p.lifetime];
        }
        if (p.kind == Kind::flash)
            check(p.size == 49 && p.lifetime == 24 && near(p.velocity.y, 0)
                  && near(p.rgb().x, 0.8), "Shell flash");
    }
    check(*std::max_element(deadlines, deadlines+121) < 12, "Identical fuses");
    for (int t = 1; t <= 300; ++t) {
        sim.tick();
        int flashes = 0, stars = 0, embers = 0;
        for (const auto& p : sim.particles()) {
            if (p.age != 0)
                continue;
            if (p.kind == Kind::flash) {
                ++flashes;
                check(p.size == 13.5 && near(p.rgb().y, 0.2), "Carrier flash");
            }
            stars += p.kind == Kind::star;
            embers += p.kind == Kind::ember;
        }
        const int due = t <= 120 ? deadlines[t] : 0;
        check(flashes == due && stars == 3*due && embers == stars, "Generation boundary");
    }
    check(sim.particles().empty(), "Terminal star burst again");

    r.primary = 1;
    r.companion = 0;
    r.fixed_children = 0;
    sim.launch({}, {}, r);
    run(sim, 150);
    for (const auto& p : sim.particles()) {
        if (p.kind == Kind::carrier) {
            const int fuse = p.lifetime;
            run(sim, fuse);
            break;
        }
    }
    check(std::any_of(sim.particles().begin(), sim.particles().end(), [](const Particle& p) {
        return p.kind == Kind::flash && p.age == 0 && p.size == 13.5;
    }), "Empty carrier lost flash");
    for (const auto& p : sim.particles())
        check(p.kind != Kind::ember || p.age > 0, "Empty carrier made embers");
}

void simultaneous()
{
    Simulation sim(55);
    Recipe r;
    r.primary = 1;
    r.trail = Trail::accelerated;
    sim.launch({-1, 0, 0}, {}, r);
    r.trail = Trail::long_glitter;
    sim.launch({1, 0, 0}, {}, r);
    run(sim, 150);
    check(count(sim, Kind::shell) == 0 && count(sim, Kind::flash) == 2 &&
          count(sim, Kind::star) == 2, "Simultaneous expiry");
    Particle fast;
    for (const auto& p : sim.particles()) {
        if (p.kind != Kind::star)
            continue;
        if (p.position.x < 0) {
            fast = p;
            const Vec3 a = p.acceleration;
            check(near(std::hypot(a.x, a.y, a.z), 5) && near(p.emitter.spacing, 0.04),
                  "Accelerated star");
        } else {
            check(p.glitter_phase >= 0 && p.lifetime >= 300 && p.emitter.drift <= 0.04,
                  "Long glitter star");
        }
    }
    sim.tick();
    for (const auto& p : sim.particles())
        if (p.kind == Kind::star && p.position.x < 0)
            check(near(p.velocity.y, (fast.velocity.y - 0.5/60)*0.985 + fast.acceleration.y/60),
                  "Acceleration after damping");
    run(sim, 150);
    check(count(sim, Kind::mote) > 0, "No persistent star trails");
    for (const auto& p : sim.particles())
        if (p.kind == Kind::mote)
            check(p.glitter_phase >= 0 && std::isfinite(p.rgb().x), "Glitter mote");
    run(sim, 500);
    check(sim.particles().empty(), "Long glitter drain");
}

void saturation()
{
    Recipe r;
    r.trail = Trail::close;
    r.density = 6;
    r.primary = 38000;
    Simulation zero(1, 0);
    check(!zero.launch({}, {}, r) && zero.dropped() == 1, "Zero capacity");
    Simulation tiny(2, 3);
    tiny.launch({}, {}, r);
    run(tiny, 150);
    check(count(tiny, Kind::flash) == 1 && count(tiny, Kind::star) == 2 &&
          tiny.dropped() > 75000, "Tiny capacity priority");
    check(tiny.launch({}, {}, r) && tiny.particles().size() == 3, "Shell priority");
    run(tiny, 600);
    check(tiny.particles().empty(), "Tiny capacity backlog");

    Simulation full(3);
    r.carriers = true;
    r.fixed_children = 150;
    full.launch({}, {}, r);
    run(full, 150);
    check(count(full, Kind::carrier) == 38000, "Full carrier population");
    for (int i = 0; i < 600 && !full.particles().empty(); ++i) {
        full.tick();
        check(full.particles().size() <= 38000, "Capacity exceeded");
    }
    check(full.dropped() > 5000000 && full.particles().empty(), "Saturation drain");
}

} // namespace

int main()
{
    trails();
    generations();
    simultaneous();
    saturation();
}
