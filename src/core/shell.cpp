#include "shell.h"

namespace fireflower {

std::optional<Detonation> Shell::tick()
{
    if (!alive())
        return std::nullopt;

    constexpr double h = 1.0 / ticks_per_second;
    constexpr double gravity = 1.0;
    constexpr double damping = 1.0 - 0.9 * h;

    position_.x += h * velocity_.x;
    position_.y += h * velocity_.y;
    position_.z += h * velocity_.z;

    velocity_.x *= damping;
    velocity_.y = damping * (velocity_.y - gravity * h);
    velocity_.z *= damping;

    ++age_;
    if (!alive())
        return Detonation{position_, velocity_};
    return std::nullopt;
}

} // namespace fireflower
