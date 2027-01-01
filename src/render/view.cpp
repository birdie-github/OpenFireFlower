#include "view.h"

#include <algorithm>
#include <cmath>

namespace fireflower::render {
namespace {

double dot(Vec3 a, Vec3 b)
{
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

Vec3 unit(Vec3 v)
{
    const double n = std::sqrt(dot(v, v));
    return {v.x/n, v.y/n, v.z/n};
}

Vec3 cross(Vec3 a, Vec3 b)
{
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

} // namespace

View orbit(double seconds, double aspect)
{
    if (!(aspect > 0) || !std::isfinite(aspect))
        aspect = 4.0/3;
    const double phase = 2*pi*seconds;
    const double r = 25 + 10*std::sin(phase/120);
    const double a = phase/128;
    const double e = pi/12*(1 + std::sin(phase/250));
    const Vec3 eye{r*std::sin(a)*std::cos(e), 12 + r*std::sin(e), r*std::cos(a)*std::cos(e)};
    const Vec3 forward = unit({-eye.x, 10-eye.y, -eye.z});
    const Vec3 right = unit(cross(forward, {0,1,0}));
    const double b = std::max(0.3, 0.4/aspect);
    return {eye, right, cross(right, forward), forward, aspect*b, b};
}

Vec3 View::rotate(Vec3 v) const
{
    return {dot(v, right), dot(v, up), dot(v, forward)};
}

Vec3 View::transform(Vec3 world) const
{
    return rotate({world.x-eye.x, world.y-eye.y, world.z-eye.z});
}

std::optional<Point> View::project(Vec3 p) const
{
    if (!(p.z >= 1 && p.z <= 400))
        return std::nullopt;
    return Point{p.x/(half_width*p.z), p.y/(half_height*p.z)};
}

void prepare(const View& view, Detail detail, const std::vector<Particle>& particles,
             std::vector<Instance>& output, double interpolation)
{
    output.clear();
    output.reserve(particles.size());
    const double scale = 0.12857/std::sqrt(2.0)*settings(detail).sprite_scale;
    for (const auto& p : particles) {
        Vec3 position = p.position;
        if (p.age > 0 && interpolation < 1) {
            const Vec3 a = p.previous_position;
            position = {a.x + interpolation*(position.x-a.x),
                        a.y + interpolation*(position.y-a.y),
                        a.z + interpolation*(position.z-a.z)};
        }
        const Vec3 center = view.transform(position);
        if (!view.project(center) || p.age >= p.lifetime || p.lifetime <= 0)
            continue;

        const bool flash = p.kind == Kind::flash;
        const bool mote = p.kind == Kind::mote;
        const bool head = p.kind == Kind::shell || p.kind == Kind::carrier;
        const bool burst = head && p.recipe.primary > 0;
        const bool trail = p.emitter.spacing > 0;
        const bool fixed = mote || trail || p.glitter_phase >= 0;
        const double remaining = 1 - double(p.age)/p.lifetime;
        const double q = scale*p.size*(flash ? 2*remaining : 1);
        const Vec3 v = view.rotate(p.velocity);
        const double speed = std::hypot(v.x, v.y);
        const bool oriented = !fixed && speed > 1e-9;
        const double ramp = std::clamp(double(p.age)/ticks_per_second - 0.1, 0.0, 1.0);
        const double stretch = oriented ? 1 + 4.5*(1.2 + burst)*speed*ramp*remaining : 1;
        const double halo = head ? q*(trail ? 23.8*1.3 : 17)*(burst ? 1.3 : 1) : 0;

        // Every corner lies within this radius, including the rear tip.
        const double reach = std::max(q*stretch, halo);
        if (std::abs(center.x) > view.half_width*center.z + reach ||
            std::abs(center.y) > view.half_height*center.z + reach)
            continue;

        const Vec3 rgb = p.rgb();
        const double fade = flash ? remaining : 1;
        const double length = std::hypot(speed, v.z);
        const double gain = fixed || length < 1e-9 ? 1 : 0.5 + 2*std::abs(v.z)/length;
        const double halo_gain = 0.2*(burst ? 2 : 1)*(trail ? 1.2 : 1)*std::min(1.0, 4*remaining);
        output.push_back({
            float(center.x), float(center.y), float(center.z), float(q),
            float(oriented ? v.x/speed : 0), float(oriented ? v.y/speed : 1),
            float(stretch), float(gain),
            float(rgb.x*fade), float(rgb.y*fade), float(rgb.z*fade),
            float(0.5*std::max(0.0, -v.z)), float(halo), float(halo_gain),
            mote ? 1u : head ? 4u : 3u, flash ? Mask::soft : Mask::spark
        });
    }
}

bool ghost_source(const View& view, const Instance& light)
{
    // Halos and flashes only. Unlike sprites, the center must be inside.
    return (light.halo_radius > 0 || light.mask == Mask::soft) &&
           light.depth >= 1 && light.depth <= 400 &&
           std::abs(light.x) < view.half_width*light.depth &&
           std::abs(light.y) < view.half_height*light.depth;
}

Vertex corner(const Instance& light, Layer layer, unsigned index)
{
    // Strip coordinates along the tip and perpendicular axes.
    const bool halo = layer == Layer::halo;
    const bool core = layer == Layer::core;
    const bool elongated = core || layer == Layer::streak;
    const double m = elongated ? light.stretch : 1;
    const Point strip[] = {{1,0}, {0,1}, {0,-1}, {-m,0}};
    const Point narrow[] = {{0.3,0}, {-0.3,0.3}, {0.3,-0.3}, {-0.8*m,0}};
    const Point uv{double(index & 1), double((index >> 1) & 1)};
    const Point a = core ? narrow[index & 3] : strip[index & 3];
    const double q = halo ? light.halo_radius : light.radius;
    const double x = light.axis_x, y = light.axis_y;
    const double gain = halo ? light.halo_gain : layer == Layer::highlight ? light.highlight :
                        index == 3 ? 0 : light.gain;
    return {{q*(a.x*x + a.y*y), q*(a.x*y - a.y*x)}, uv, gain, halo ? Mask::soft : light.mask};
}

double coverage(Mask mask, Point uv)
{
    const double r = std::hypot(2*uv.x-1, 2*uv.y-1);
    if (r >= 1)
        return 0;
    return mask == Mask::spark ? std::sqrt(1-r*r) : (1-r)*(1-r);
}

Vec3 accumulate(Vec3 background, Vec3 light, double weight)
{
    auto add = [weight](double a, double b) { return std::clamp(a + b*weight, 0.0, 1.0); };
    return {add(background.x, light.x), add(background.y, light.y), add(background.z, light.z)};
}

} // namespace fireflower::render
