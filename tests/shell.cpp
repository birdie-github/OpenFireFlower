#include "core/shell.h"

#include <cmath>
#include <iostream>

namespace {

bool near(double actual, double expected)
{
    return std::abs(actual - expected) <= 0.0001;
}

bool flight()
{
    fireflower::Shell shell({0, 0, 0}, {0, 15, 0});
    if (shell.age_ticks() != 0 || !shell.alive())
        return false;

    for (int tick = 1; tick <= 300; ++tick) {
        const auto event = shell.tick();
        const auto p = shell.position();
        const auto v = shell.velocity();
        if (event.has_value() != (tick == 150) || shell.alive() != (tick < 150)
            || shell.age_ticks() != (tick < 150 ? tick : 150)
            || (tick == 1 && !(near(p.y, 0.25) && near(v.y, 14.758583)))
            || (tick == 60 && !(near(p.y, 9.567106) && near(v.y, 5.404605)))
            || (tick >= 150 && !(near(p.y, 13.293636) && near(v.y, 0.573227)))
            || (event && !(near(event->position.y, 13.293636)
                           && near(event->velocity.y, 0.573227)))) {
            std::cerr << "Tick " << tick << " age " << shell.age_ticks()
                      << " y " << p.y << " vy " << v.y << " event " << bool(event) << '\n';
            return false;
        }
    }
    return true;
}

bool lateral_motion()
{
    fireflower::Shell shell({1, 0, -2}, {-3, 15, 4});
    for (int i = 1; i < 150; ++i)
        if (shell.tick())
            return false;

    const auto event = shell.tick();
    // Sum the geometric series of pre-damping velocities.
    const double remaining = std::pow(0.985, 150);
    const double travel = (1 - remaining) / 0.9;
    return event && near(event->position.x, 1 - 3 * travel)
        && near(event->position.z, -2 + 4 * travel)
        && near(event->velocity.x, -3 * remaining)
        && near(event->velocity.z, 4 * remaining);
}

} // namespace

int main()
{
    if (!flight())
        return 1;
    if (!lateral_motion()) {
        std::cerr << "Incorrect lateral motion at detonation\n";
        return 1;
    }
}
