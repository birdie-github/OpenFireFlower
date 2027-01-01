#include "shell.h"

namespace fireflower {

void advance(Vec3& position, Vec3& velocity, double gravity)
{
    constexpr double h = 1.0 / ticks_per_second;
    constexpr double damping = 1.0 - 0.9 * h;

    position.x += h * velocity.x;
    position.y += h * velocity.y;
    position.z += h * velocity.z;

    velocity.x *= damping;
    velocity.y = damping * (velocity.y - gravity * h);
    velocity.z *= damping;
}

std::optional<Detonation> Shell::tick()
{
    if (!alive())
        return std::nullopt;

    advance(position_, velocity_, 1.0);
    ++age_;
    if (!alive())
        return Detonation{position_, velocity_};
    return std::nullopt;
}

} // namespace fireflower
