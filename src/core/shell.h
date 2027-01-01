#pragma once

#include <optional>

namespace fireflower {

inline constexpr int ticks_per_second = 60;

struct Vec3 {
    double x, y, z;
};

void advance(Vec3& position, Vec3& velocity, double gravity);

struct Detonation {
    Vec3 position;
    Vec3 velocity;
};

class Shell {
public:
    static constexpr int fuse_ticks = 5 * ticks_per_second / 2;

    Shell(Vec3 position, Vec3 velocity) : position_(position), velocity_(velocity) {}

    Vec3 position() const { return position_; }
    Vec3 velocity() const { return velocity_; }
    int age_ticks() const { return age_; }
    bool alive() const { return age_ < fuse_ticks; }

    // Expired shells stay inert until removed by the caller.
    [[nodiscard]] std::optional<Detonation> tick();

private:
    Vec3 position_;
    Vec3 velocity_;
    int age_ = 0;
};

} // namespace fireflower
