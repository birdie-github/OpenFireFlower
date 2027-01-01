#include "simulation.h"

#include <algorithm>
#include <cmath>

namespace fireflower {
namespace {

constexpr double h = 1.0 / ticks_per_second;

Vec3 offset(Vec3 p, Vec3 v, double scale)
{
    return {p.x + v.x*scale, p.y + v.y*scale, p.z + v.z*scale};
}

int ticks(double seconds)
{
    return std::max(1, int(std::ceil(seconds * ticks_per_second)));
}

int priority(Kind kind)
{
    switch (kind) {
    case Kind::mote:
    case Kind::ember: return 0;
    case Kind::spray:
    case Kind::star: return 1;
    case Kind::flash: return 2;
    default: return 3;
    }
}

Emitter emitter(Sampler& rng, const Recipe& r, bool launch)
{
    if (r.trail == Trail::off)
        return {};
    const bool slow = r.trail == Trail::long_glitter;
    const bool close = r.trail == Trail::close;
    const int factor = close ? 3 : r.trail == Trail::accelerated ? 2 : 1;
    const double spacing = (launch ? 0.06 : 0.24) / (r.density * factor);
    const double life = launch ? (slow ? 2.15 : close ? 1.65 : 1.4)
                               : rng.uniform(0.5, 2) + (slow ? 3 : close ? 1 : 0);
    const double drift = slow ? rng.uniform(0.01, 0.04)
                              : launch ? rng.uniform(0, 0.3) : rng.uniform(0.1, 0.4);
    return {0.02, spacing, life, drift};
}

bool bursting(const Particle& p)
{
    return p.kind == Kind::shell || p.kind == Kind::carrier;
}

} // namespace

Deposits Emitter::consume(double elapsed)
{
    if (!(spacing > 0))
        return {};
    const double first = remaining;
    remaining -= elapsed;
    // Include deadlines on the right boundary despite accumulated roundoff.
    const int count = remaining > 1e-12 ? 0 : 1 + int(std::floor((1e-12-remaining)/spacing));
    remaining += count * spacing;
    return {count, first, spacing};
}

Vec3 Particle::rgb() const
{
    const Vec3 base = color(from, to, double(age)/lifetime, envelope);
    if (glitter_phase < 0)
        return base;
    return offset({}, base, (1 + std::sin(glitter_phase + 31.4*age*h))/2);
}

Simulation::Simulation(std::uint32_t seed, int capacity)
    : capacity_(std::clamp(capacity, 0, limit)), rng_(seed), effects_(seed ^ 0x9e3779b9u)
{
    live_.reserve(capacity_);
    previous_.reserve(capacity_);
    for (auto& slots : replaceable_)
        slots.reserve(capacity_);
}

// Indices stay valid until the next buffer swap. Higher priorities can
// reclaim lower ones without scanning the population for each birth.
int Simulation::admit(int count, Kind kind)
{
    int room = capacity_ - int(live_.size());
    for (int i = 0; i < priority(kind); ++i)
        room += int(replaceable_[i].size());
    const int accepted = std::min(count, room);
    dropped_ += count - accepted;
    return accepted;
}

void Simulation::put(const Particle& p)
{
    int index = int(live_.size());
    if (index < capacity_) {
        live_.push_back(p);
    } else {
        for (auto& slots : replaceable_) {
            if (slots.empty())
                continue;
            index = slots.back();
            slots.pop_back();
            live_[index] = p;
            ++dropped_;
            break;
        }
    }
    const int rank = priority(p.kind);
    if (rank < 3)
        replaceable_[rank].push_back(index);
}

bool Simulation::launch(Vec3 position, Vec3 velocity, Recipe r)
{
    if (!admit(1, Kind::shell))
        return false;
    r.density = std::clamp(r.density, 1, 6);
    r.primary = std::clamp(r.primary, 0, limit);
    r.companion = std::clamp(r.companion, 0, limit);
    Particle p;
    p.position = position;
    p.velocity = velocity;
    p.to = r.primary_color;
    p.recipe = r;
    if (r.comet) {
        p.kind = Kind::comet;
        p.from = r.primary_color;
        p.to = {0.7, 0.4, 0};
        p.emitter = {0.02, 0.06/r.density, 0, effects_.uniform(0.1, 1.5)};
    } else {
        p.emitter = emitter(effects_, r, true);
    }
    put(p);
    return true;
}

void Simulation::flash(const Particle& parent)
{
    if (!admit(1, Kind::flash))
        return;
    Particle p;
    p.kind = Kind::flash;
    p.lifetime = ticks(0.4);
    p.position = parent.position;
    const Vec3 direction = Directions(parent.velocity).sample(effects_, Band::ring());
    p.velocity = offset({}, direction, 1.9 * effects_.uniform(1.9, 2));
    const bool shell = parent.kind == Kind::shell;
    p.size = shell ? 49 : 13.5;
    p.from = p.to = offset({}, parent.to, shell ? 0.8 : 0.5);
    put(p);
}

void Simulation::group(const Particle& parent, bool companion)
{
    const Recipe& r = parent.recipe;
    const bool child = parent.kind == Kind::carrier;
    const bool carriers = r.carriers && !child && !companion;
    const Kind kind = carriers ? Kind::carrier : Kind::star;
    const int count = admit(companion ? r.companion : r.primary, kind);
    if (!count)
        return;

    const Band band = r.fixed_shape ? *r.fixed_shape : rng_.shape();
    const GroupVelocity velocities(rng_, parent.velocity, band, companion && r.dense ? 2 : 0);
    const Emitter trail = emitter(effects_, r, false);
    const bool pulse = !carriers && r.pulse && (!child || rng_.uniform(0, 1) < 0.5);
    const double shift = r.trail == Trail::long_glitter ? 3 :
                         r.trail == Trail::close ? 1 : r.trail == Trail::accelerated ? -1 : 0;
    const double low = carriers ? rng_.uniform(0, 1.6) : (child || companion ? 1 : 2) + shift;
    const double high = carriers ? 2 : 2.5 + shift;
    const Vec3 target = carriers ? Vec3{rng_.uniform(0, 1), 0.4, 0} : Vec3{0.7, 0.4, 0};
    const Directions isotropic({0, 1, 0});
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = kind;
        p.position = parent.position;
        p.velocity = velocities.sample(rng_);
        p.lifetime = ticks(rng_.uniform(low, high));
        p.from = companion ? r.companion_color : parent.to;
        p.to = target;
        p.envelope = pulse ? Envelope::pulse : Envelope::ordinary;
        if (r.glitter || r.trail == Trail::long_glitter)
            p.glitter_phase = effects_.uniform(0, 2*pi);
        if (r.trail == Trail::accelerated)
            p.acceleration = offset({}, isotropic.sample(rng_, {}), 5);
        p.emitter = trail;
        if (trail.spacing > 0)
            p.emitter.remaining = effects_.uniform(0.1, 1.1);
        if (carriers) {
            p.recipe = r;
            const int bound = 25*r.density / (r.trail == Trail::off ? 1 : 3);
            p.recipe.primary = r.fixed_children ? std::clamp(*r.fixed_children, 0, limit)
                                                : int(rng_.uniform(0, bound));
            p.recipe.companion = 0;
        }
        put(p);
    }
}

void Simulation::embers(Vec3 position, int requested)
{
    const int count = admit(requested, Kind::ember);
    const Directions sphere({0, 1, 0});
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = Kind::ember;
        p.position = position;
        const Vec3 direction = sphere.sample(effects_, {});
        p.velocity = offset({}, direction, 1.9 * effects_.uniform(0.2, 0.5));
        p.lifetime = ticks(effects_.uniform(0.5, 1.5));
        p.size = 0.4;
        p.from = {1, 0.5, 0.2};
        p.to = {0.25, 0.12, 0.05};
        put(p);
    }
}

void Simulation::spray(Vec3 position, int density)
{
    const int requested = int(effects_.uniform(0, 9*density));
    const int count = admit(requested, Kind::spray);
    if (count) {
        const Directions sphere({0, 1, 0});
        // The instantaneous source has no travel time. Only the drift axis survives.
        const Directions directions(sphere.sample(effects_, {}));
        const double start = effects_.uniform(0, pi/2);
        const Band band = Band::polar(start, effects_.uniform(0, pi/2));
        const double speed = effects_.uniform(0.5, 1.5);
        Particle p;
        p.kind = Kind::spray;
        p.position = position;
        p.lifetime = ticks(effects_.uniform(0.2, 1.5));
        p.size = 0.8;
        p.from = {effects_.uniform(0,1), effects_.uniform(0,1), effects_.uniform(0,1)};
        p.to = {0.7, 0.4, 0};
        for (int i = 0; i < count; ++i) {
            const Vec3 direction = directions.sample(effects_, band);
            p.velocity = offset({}, direction, 1.9*effects_.uniform(0, speed));
            put(p);
        }
    }
    embers(position, requested);
}

void Simulation::deposits(const Particle& source, Deposits due, Vec3 start)
{
    const bool comet = source.kind == Kind::comet;
    const int count = comet ? due.count : admit(due.count, Kind::mote);
    const Directions sphere({0, 1, 0});
    const Emitter& e = source.emitter;
    const Vec3 segment = offset(source.position, start, -1);
    for (int i = 0; i < count; ++i) {
        const double fraction = std::clamp((due.first + i*due.spacing)/h, 0.0, 1.0);
        const Vec3 position = offset(start, segment, fraction);
        if (comet) {
            spray(position, source.recipe.density);
            continue;
        }
        const double u = (source.age - 1 + fraction) / source.lifetime;
        Particle p;
        p.kind = Kind::mote;
        p.position = position;
        const Vec3 direction = sphere.sample(effects_, {});
        p.velocity = offset({}, direction, effects_.uniform(0, e.drift));
        p.lifetime = ticks(e.base_life * (1 - 0.8*u));
        p.size = (source.kind == Kind::shell ? 1.12 : 0.64) * effects_.uniform(0.5, 1.5);
        p.from = source.from;
        p.to = source.to;
        if (source.glitter_phase >= 0)
            p.glitter_phase = effects_.uniform(0, 2*pi);
        put(p);
    }
}

void Simulation::tick()
{
    previous_.swap(live_);
    live_.clear();
    for (auto& slots : replaceable_)
        slots.clear();

    for (auto& p : previous_) {
        p.previous_position = p.position;
        if (p.kind == Kind::mote) {
            p.position = offset(p.position, p.velocity, h);
        } else {
            const double gravity = p.kind == Kind::comet ? 6 : p.kind == Kind::shell ? 1 :
                                   (p.kind == Kind::flash || p.kind == Kind::spray) ? 0 :
                                   p.kind == Kind::ember ? 0.3 : 0.5;
            advance(p.position, p.velocity, gravity);
            p.velocity = offset(p.velocity, p.acceleration, h);
        }
        ++p.age;
        if (p.age < p.lifetime) {
            Particle survivor = p;
            survivor.emitter.consume(h);
            put(survivor);
        }
    }

    for (const auto& p : previous_)
        if (bursting(p) && p.age == p.lifetime)
            flash(p);
    for (const auto& p : previous_) {
        if (bursting(p) && p.age == p.lifetime) {
            group(p, false);
            if (p.recipe.companion)
                group(p, true);
        }
    }
    for (auto& p : previous_) {
        if (bursting(p) && p.age == p.lifetime)
            embers(p.position, p.recipe.primary);
        if (p.emitter.spacing > 0) {
            const Deposits due = p.emitter.consume(h);
            if (due.count)
                deposits(p, due, p.previous_position);
        }
    }
}

} // namespace fireflower
