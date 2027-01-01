#pragma once

#include "burst.h"

#include <array>
#include <cstddef>
#include <optional>

namespace fireflower {

enum class Kind { shell, carrier, star, ember, flash, mote, comet, spray };
enum class Trail { off, standard, close, accelerated, long_glitter };

struct Recipe {
    int primary = 200;
    int companion = 0;
    bool carriers = false;
    std::optional<int> fixed_children;
    int density = 3;
    Trail trail = Trail::off;
    bool pulse = false;
    bool glitter = false;
    bool dense = false;
    bool comet = false;
    Vec3 primary_color{1, 0, 0};
    Vec3 companion_color{0, 0, 1};
    std::optional<Band> fixed_shape;
};

struct Deposits {
    int count;
    double first, spacing; // Seconds from the start of this tick.
};

struct Emitter {
    double remaining = 0, spacing = 0, base_life = 0, drift = 0;
    Deposits consume(double elapsed);
};

struct Particle {
    Kind kind = Kind::shell;
    Vec3 position{}, velocity{}, acceleration{}, previous_position{};
    int age = 0, lifetime = Shell::fuse_ticks;
    Vec3 from{1, 1, 1}, to{};
    double size = 1, glitter_phase = -1;
    Envelope envelope = Envelope::ordinary;
    Emitter emitter{};
    Recipe recipe{}; // Snapshot for bursting parents only.

    Vec3 rgb() const;
};

class Simulation {
public:
    static constexpr int limit = 38000;
    explicit Simulation(std::uint32_t seed, int capacity = limit);
    bool launch(Vec3 position, Vec3 velocity, Recipe recipe);
    void tick();
    const std::vector<Particle>& particles() const { return live_; }
    std::uint64_t dropped() const { return dropped_; }

private:
    int admit(int count, Kind kind);
    void put(const Particle& particle);
    void group(const Particle& parent, bool companion);
    void flash(const Particle& parent);
    void embers(Vec3 position, int requested);
    void spray(Vec3 position, int density);
    void deposits(const Particle& source, Deposits due, Vec3 start);

    int capacity_;
    Sampler rng_, effects_;
    std::vector<Particle> live_, previous_;
    std::array<std::vector<int>, 3> replaceable_;
    std::uint64_t dropped_ = 0;
};

} // namespace fireflower
