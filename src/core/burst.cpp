#include "burst.h"

#include <algorithm>
#include <cmath>

namespace fireflower {
namespace {

Vec3 scaled(Vec3 v, double s)
{
    return {v.x * s, v.y * s, v.z * s};
}

Vec3 add(Vec3 a, Vec3 b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 cross(Vec3 a, Vec3 b)
{
    return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}

Vec3 unit(Vec3 v)
{
    const double length = std::hypot(v.x, v.y, v.z);
    if (length == 0)
        return {0, 1, 0};
    return {v.x / length, v.y / length, v.z / length};
}

} // namespace

Band Band::polar(double start, double width)
{
    start = std::clamp(start, 0.0, pi);
    return {std::cos(std::clamp(start + width, start, pi)), std::cos(start)};
}

double Sampler::uniform(double low, double high)
{
    if (low == high)
        return low;
    const double fraction = engine_() * 0x1p-32;
    return std::min(low + (high - low) * fraction, std::nextafter(high, low));
}

Band Sampler::shape()
{
    if (uniform(0, 1) < 0.3)
        return {};
    if (uniform(0, 1) < 0.4)
        return Band::ring();
    const double start = uniform(0, pi / 2);
    return Band::polar(start, uniform(0, pi));
}

Directions::Directions(Vec3 axis) : n_(unit(axis))
{
    const double x = std::abs(n_.x), y = std::abs(n_.y), z = std::abs(n_.z);
    const Vec3 helper = x <= y && x <= z ? Vec3{1, 0, 0}
                      : y <= z ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
    p_ = unit(cross(n_, helper));
    q_ = cross(n_, p_);
}

Vec3 Directions::sample(Sampler& rng, Band band) const
{
    const double phi = rng.uniform(0, 2 * pi);
    const double mu = rng.uniform(band.low, band.high);
    const Vec3 radial = add(scaled(p_, std::cos(phi)), scaled(q_, std::sin(phi)));
    return add(scaled(n_, mu), scaled(radial, std::sqrt(std::max(0.0, 1 - mu*mu))));
}

Vec3 color(Vec3 from, Vec3 to, double fraction, Envelope envelope)
{
    const double u = std::clamp(fraction, 0.0, 1.0);
    if (u == 1)
        return {};
    const double gain = envelope == Envelope::pulse ? std::sin(pi*u*u)
                                                     : std::min(1.0, 3*(1-u));
    return scaled(add(scaled(from, 1-u), scaled(to, u)), gain);
}

GroupVelocity::GroupVelocity(Sampler& rng, Vec3 axis, Band band, double boost)
    : directions_(axis), band_(band), base_(rng.uniform(1, 3) + boost),
      spread_(rng.uniform(0, rng.uniform(0, 1) < 0.4 ? 0.1 : 1.0))
{
}

Vec3 GroupVelocity::sample(Sampler& rng) const
{
    const Vec3 direction = directions_.sample(rng, band_);
    return scaled(direction, 1.9 * rng.uniform(base_, base_ + spread_));
}

Burst::Burst(Detonation origin, Sampler& rng, Band band, int count,
             Vec3 primary, Envelope envelope)
    : primary_(primary), envelope_(envelope)
{
    count = std::clamp(count, 0, 38000);
    stars_.reserve(count);
    const GroupVelocity velocities(rng, origin.velocity, band);
    for (int i = 0; i < count; ++i) {
        const Vec3 velocity = velocities.sample(rng);
        const int ticks = static_cast<int>(std::ceil(rng.uniform(2, 2.5) * ticks_per_second));
        stars_.push_back({origin.position, velocity, ticks});
    }
}

void Burst::tick()
{
    if (stars_.empty())
        return;
    ++age_;
    for (auto& star : stars_)
        advance(star.position, star.velocity, 0.5);
    stars_.erase(std::remove_if(stars_.begin(), stars_.end(), [this](const Star& star) {
        return age_ >= star.lifetime_ticks;
    }), stars_.end());
}

Vec3 Burst::star_color(const Star& star) const
{
    return color(primary_, {0.7, 0.4, 0}, double(age_) / star.lifetime_ticks, envelope_);
}

} // namespace fireflower
