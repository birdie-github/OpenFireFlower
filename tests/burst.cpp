#include "core/burst.h"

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

double dot(Vec3 a, Vec3 b)
{
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

bool close(Vec3 a, Vec3 b)
{
    return std::abs(a.x-b.x) < 1e-5 && std::abs(a.y-b.y) < 1e-5
        && std::abs(a.z-b.z) < 1e-5;
}

void distribution(Vec3 axis)
{
    Sampler rng(2027);
    Directions directions(axis);
    if (dot(axis, axis) == 0)
        axis = {0, 1, 0};
    const double length = std::sqrt(dot(axis, axis));
    const Band clipped = Band::polar(pi/3, 5*pi/6);
    check(std::abs(clipped.low + 1) < 1e-5 && std::abs(clipped.high - 0.5) < 1e-5,
          "Incorrect clipped band");
    for (Band band : {Band{}, Band::ring(), clipped, Band::polar(pi/3, 0)}) {
        double mean = 0, second = 0;
        Vec3 sum{};
        constexpr int count = 10000;
        for (int i = 0; i < count; ++i) {
            const Vec3 v = directions.sample(rng, band);
            const double mu = dot(axis, v) / length;
            check(std::abs(dot(v, v) - 1) < 1e-5, "Invalid unit direction");
            check(mu >= band.low - 1e-5 && mu <= band.high + 1e-5, "Outside band");
            mean += mu / count;
            second += mu * mu / count;
            sum.x += v.x / count;
            sum.y += v.y / count;
            sum.z += v.z / count;
        }
        const double a = band.low, b = band.high;
        check(std::abs(mean - (a+b)/2) < 0.025, "Axial mean");
        check(std::abs(second - (a*a+a*b+b*b)/3) < 0.025, "Axial second moment");
        check(dot(sum, sum) - mean*mean < 0.025*0.025, "Azimuthal bias");
    }
}

void colors()
{
    const Vec3 white{1, 1, 1}, amber{0.7, 0.4, 0};
    check(close(color(white, amber, 0.5, Envelope::ordinary), {0.85, 0.70, 0.50}),
          "Ordinary midpoint");
    check(close(color(white, amber, 0.9, Envelope::ordinary), {0.219, 0.138, 0.030}),
          "Ordinary fade");
    auto pulse = [=](double u) { return color(white, white, u, Envelope::pulse); };
    check(close(pulse(0), {}) && close(pulse(1), {}) &&
          close(pulse(1/std::sqrt(2.0)), white) &&
          close(pulse(0.5), {0.707107, 0.707107, 0.707107}), "Pulse curve");
}

void flight()
{
    Shell shell({1, 0, 2}, {3, 15, -1});
    for (int i = 1; i < 150; ++i)
        check(!shell.tick(), "Premature burst");
    const auto event = shell.tick();
    check(event.has_value(), "Missing detonation");
    Sampler rng(42), replay(42);
    Burst group(*event, rng, Band::ring(), 200, {1, 0, 0}, Envelope::pulse);
    Burst copy(*event, replay, Band::ring(), 200, {1, 0, 0}, Envelope::pulse);
    check(group.stars().size() == 200 && copy.stars().size() == 200, "Star count");
    int deaths[151]{};
    for (std::size_t i = 0; i < group.stars().size(); ++i) {
        const auto& s = group.stars()[i];
        const auto& other = copy.stars()[i];
        check(close(s.position, event->position) && close(group.star_color(s), {}), "Birth");
        check(std::abs(dot(s.velocity, event->velocity)) < 1e-5, "Ring orientation");
        check(close(s.velocity, other.velocity) && s.lifetime_ticks == other.lifetime_ticks,
              "Seed replay");
        check(s.lifetime_ticks >= 120 && s.lifetime_ticks <= 150, "Star lifetime");
        ++deaths[s.lifetime_ticks];
    }
    const auto first = group.stars().front();
    std::size_t live = 200;
    for (int tick = 1; tick <= 150; ++tick) {
        group.tick();
        live -= deaths[tick];
        check(group.stars().size() == live, "Wrong expiry tick");
        if (tick == 1) {
            const auto& star = group.stars().front();
            check(std::abs(star.position.y - first.position.y - first.velocity.y/60) < 1e-5
                  && std::abs(star.velocity.y - (first.velocity.y - 0.5/60)*0.985) < 1e-5,
                  "First star step");
        }
    }
    group.tick();
    check(group.stars().empty(), "Terminal group did not drain");
}

} // namespace

int main()
{
    for (Vec3 axis : {Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}, Vec3{1,2,3},
                      Vec3{1e-12,1,0}, Vec3{}})
        distribution(axis);
    Sampler rng(123);
    int spheres = 0, rings = 0;
    for (int i = 0; i < 10000; ++i) {
        const Band band = rng.shape();
        spheres += band.low == -1 && band.high == 1;
        rings += band.low == 0 && band.high == 0;
    }
    check(std::abs(spheres - 3000) < 200 && std::abs(rings - 2800) < 200,
          "Shape probabilities");
    colors();
    flight();
}
