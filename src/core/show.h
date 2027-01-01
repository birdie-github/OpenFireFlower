#pragma once

#include "simulation.h"

namespace fireflower {

enum class Detail { low, medium, high, maximum };

struct Settings {
    int divisor, density;
    double sprite_scale;
};

Settings settings(Detail detail);
double threshold(double seconds, double phase, Detail detail);

struct Counts {
    int low, high;
    int sample(double fraction) const;
};
Counts counts(const Recipe& recipe);

struct Launch {
    Vec3 position, velocity;
    Recipe recipe;
    bool overridden = false;
    bool companion_enabled = false;
};

// Independent fractions in [0,1). Named inputs allow exact boundary tests.
struct Choices {
    double override_draw, carrier, companion, dense, trails, slow, accelerated,
           close, pulse, glitter, comet;
};

Launch choose(int selector, Detail detail, Sampler& rng, Choices choices);
Launch sample_launch(int selector, Detail detail, Sampler& rng);

class Show {
public:
    explicit Show(std::uint32_t seed, Detail detail = Detail::medium,
                  int capacity = Simulation::limit, std::optional<double> initial_phase = {});
    std::optional<Launch> tick();
    const Simulation& simulation() const { return simulation_; }
    int selector() const { return selector_; }
    std::uint64_t elapsed() const { return elapsed_; }
    std::uint64_t next_epoch() const { return next_epoch_; }
    double phase() const { return phase_; }

private:
    Detail detail_;
    Sampler timing_, recipes_;
    Simulation simulation_;
    double phase_;
    std::uint64_t elapsed_ = 0, next_epoch_ = 10 * ticks_per_second;
    int selector_ = 6, credit_ = 0;
    bool slow_ = false;
};

} // namespace fireflower
