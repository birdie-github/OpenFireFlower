#include "render/view.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace fireflower;
using namespace fireflower::render;

namespace {

void check(bool ok, const char* message)
{
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

bool near(double a, double b)
{
    return std::abs(a-b) < 1e-5;
}

void camera()
{
    const View v = orbit(0, 4.0/3);
    check(near(v.eye.x, 0) && near(v.eye.y, 18.47048) && near(v.eye.z, 24.14815), "Eye");
    const auto edge = v.project({4,3,10});
    check(edge && near(edge->x, 1) && near(edge->y, 1), "Reference frustum");
    for (double t : {0., 30., 90., 128.}) {
        const View moving = orbit(t, 16.0/9);
        const auto aim = moving.project(moving.transform({0,10,0}));
        check(aim && near(aim->x, 0) && near(aim->y, 0), "Aim");
        const Vec3 eye = moving.eye;
        if (t == 30 || t == 90)
            check(near(std::hypot(eye.x, eye.y-12, eye.z), t == 30 ? 35 : 15), "Orbit");
        check(near(moving.half_height, 0.3), "Wide frame");
    }
    const View portrait = orbit(0, 9.0/16);
    const auto p = portrait.project({1,1,10});
    check(near(portrait.half_width, 0.4) && p && near(9*p->x, 16*p->y), "Portrait circles");
}

const View front{{}, {1,0,0}, {0,1,0}, {0,0,-1}, 0.4, 0.3};

Instance draw(const Particle& p, Detail detail = Detail::medium)
{
    std::vector<Instance> lights;
    prepare(front, detail, {p}, lights);
    check(lights.size() == 1, "Unexpected cull");
    return lights.front();
}

void geometry()
{
    Particle p;
    p.position = {0,0,-10};
    p.velocity = {5,0,3};
    p.age = 30;
    p.lifetime = 120;
    const auto tip = draw(p);
    const Vertex tail = corner(tip, Layer::streak, 3);
    check(near(tip.stretch, 15.85) && std::abs(tail.offset.x + 1.441) < 0.001 &&
          near(tail.offset.y, 0) && tail.gain == 0 && tail.uv.x == 1 && tail.uv.y == 1,
          "Tail reach and fade");
    const Vertex core = corner(tip, Layer::core, 1);
    check(near(core.offset.x, -0.3*tip.radius) && near(core.offset.y, -0.3*tip.radius),
          "Core handedness");
    check(tip.layers == 4 && near(tip.halo_radius, 17*1.3*tip.radius) &&
          corner(tip, Layer::halo, 0).mask == Mask::soft, "Halo");
    p.velocity.z = -3;
    const auto away = draw(p);
    check(near(tip.highlight, 1.5) && away.highlight == 0 && near(tip.gain, away.gain)
          && near(tip.stretch, away.stretch), "Signed highlight");
    check(near(draw(p, Detail::maximum).radius, 0.8*tip.radius), "Maximum scale");
    p.velocity = {0,0,3};
    const auto axial = draw(p);
    check(axial.axis_y == 1 && axial.stretch == 1 && axial.highlight == 1.5 &&
          near(corner(axial, Layer::streak, 1).offset.x, axial.radius), "View parallel");
    p.velocity = {};
    check(draw(p).gain == 1 && draw(p).highlight == 0, "Stationary");
    p.velocity = {5,0,0};
    p.emitter.spacing = 0.02;
    check(draw(p).stretch == 1 && draw(p).halo_radius > tip.halo_radius, "Emitter");
    p.emitter = {};
    p.kind = Kind::mote;
    check(draw(p).layers == 1 && draw(p).axis_y == 1, "Mote");
    p.kind = Kind::star;
    p.glitter_phase = 0;
    check(draw(p).stretch == 1 && draw(p).gain == 1, "Glitter");
}

void clipping()
{
    Particle p;
    std::vector<Instance> lights;
    for (double depth : {-1., 0., 0.99, 401.}) {
        p.position.z = -depth;
        prepare(front, Detail::low, {p}, lights);
        check(lights.empty(), "Depth clip");
    }
    p.position = {2,0,-10};
    p.previous_position = {0,0,-10};
    prepare(front, Detail::medium, {p}, lights, 0.25);
    check(lights.size() == 1 && near(lights.front().x, 2), "Newborn interpolation");
    p.age = 1;
    prepare(front, Detail::medium, {p}, lights, 0.25);
    check(lights.size() == 1 && near(lights.front().x, 0.5), "Survivor interpolation");
    p.position = {5,0,-10};
    check(draw(p).layers == 4, "Visible halo outside frame");
    check(!ghost_source(front, draw(p)), "Outside halo produced ghosts");
    p.position.x = 4;
    check(!ghost_source(front, draw(p)), "Border halo produced ghosts");
    p.position.x = 0;
    check(ghost_source(front, draw(p)), "Centered halo omitted");
    p.position.x = 5;
    p.kind = Kind::star;
    p.velocity = {10,0,0};
    p.age = 30;
    check(draw(p).stretch > 12, "Visible tail outside frame");
    p.position.x = 10;
    prepare(front, Detail::low, {p}, lights);
    check(lights.empty(), "Side clip");
}

void light()
{
    Particle flash;
    flash.position.z = -25;
    flash.kind = Kind::flash;
    flash.size = 49;
    flash.lifetime = 24;
    flash.age = 18;
    flash.to = flash.from;
    Particle star;
    star.kind = Kind::star;
    star.position.z = -25;
    std::vector<Instance> lights;
    prepare(front, Detail::medium, {flash, star}, lights);
    check(lights.size() == 2 && lights[0].layers == 3 && near(lights[0].red, 0.1875)
          && near(lights[0].radius, 0.5*49*lights[1].radius), "Flash contraction");
    check(ghost_source(front, lights[0]) && !ghost_source(front, lights[1]), "Ghost eligibility");
    for (Layer layer : {Layer::streak, Layer::core, Layer::highlight})
        check(corner(lights[0], layer, 0).mask == Mask::soft &&
              corner(lights[1], layer, 0).mask == Mask::spark, "Mask isolation");
    check(near(coverage(Mask::spark, {0.75,0.5}), std::sqrt(0.75)) &&
          near(coverage(Mask::soft, {0.75,0.5}), 0.25), "Mask profiles");
    for (Mask mask : {Mask::spark, Mask::soft})
        check(coverage(mask, {0,0}) == 0 && coverage(mask, {0.5,0.5}) == 1, "Mask bounds");
    const Vec3 sum = accumulate({0.8,0.1,0.3}, {0.5,0.4,0.1}, 1);
    check(sum.x == 1 && near(sum.y, 0.5) && near(sum.z, 0.4), "Additive saturation");
}

} // namespace

int main()
{
    camera();
    geometry();
    clipping();
    light();
}
