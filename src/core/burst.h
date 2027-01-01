#pragma once

#include "shell.h"

#include <cstdint>
#include <random>
#include <vector>

namespace fireflower {

inline constexpr double pi = 3.141592653589793;

struct Band {
    double low = -1, high = 1; // Cosine bounds, defaulting to a sphere.
    static Band ring() { return {0, 0}; }
    static Band polar(double start, double width);
};

class Sampler {
public:
    explicit Sampler(std::uint32_t seed) : engine_(seed) {}
    double uniform(double low, double high);
    Band shape();

private:
    std::mt19937 engine_;
};

class Directions {
public:
    explicit Directions(Vec3 axis);
    Vec3 sample(Sampler& rng, Band band) const;

private:
    Vec3 n_, p_, q_;
};

class GroupVelocity {
public:
    GroupVelocity(Sampler& rng, Vec3 axis, Band band, double boost = 0);
    Vec3 sample(Sampler& rng) const;

private:
    Directions directions_;
    Band band_;
    double base_, spread_;
};

enum class Envelope { ordinary, pulse };
Vec3 color(Vec3 from, Vec3 to, double fraction, Envelope envelope);

struct Star {
    Vec3 position, velocity;
    int lifetime_ticks;
};

class Burst {
public:
    Burst(Detonation origin, Sampler& rng, Band band, int count,
          Vec3 primary, Envelope envelope);
    void tick();
    const std::vector<Star>& stars() const { return stars_; }
    Vec3 star_color(const Star& star) const;

private:
    std::vector<Star> stars_;
    Vec3 primary_;
    Envelope envelope_;
    int age_ = 0; // All members of this group are born together.
};

} // namespace fireflower
