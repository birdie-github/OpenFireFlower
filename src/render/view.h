#pragma once

#include "core/show.h"

namespace fireflower::render {

struct Point { double x, y; };

struct View {
    Vec3 eye, right, up, forward;
    double half_width, half_height;

    Vec3 rotate(Vec3 vector) const;
    Vec3 transform(Vec3 world) const;
    // View space to NDC. Retain offscreen coordinates for partially visible lights.
    std::optional<Point> project(Vec3 position) const;
};

View orbit(double seconds, double aspect);

enum class Mask { spark, soft };
enum class Layer { streak, core, highlight, halo };

// One view-space record per visible particle. Axis is the unit tip direction.
struct Instance {
    float x, y, depth, radius;
    float axis_x, axis_y, stretch, gain;
    float red, green, blue, highlight;
    float halo_radius, halo_gain;
    unsigned layers;
    Mask mask;
};

struct Vertex {
    Point offset, uv;
    double gain;
    Mask mask;
};

void prepare(const View& view, Detail detail, const std::vector<Particle>& particles,
             std::vector<Instance>& output, double interpolation = 1);
bool ghost_source(const View& view, const Instance& light);
Vertex corner(const Instance& light, Layer layer, unsigned index);
double coverage(Mask mask, Point uv);
Vec3 accumulate(Vec3 background, Vec3 light, double weight);

} // namespace fireflower::render
