#pragma once

#include "render/view.h"

class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    int draw(const fireflower::render::View& view,
             const std::vector<fireflower::render::Instance>& lights, int width, int height);
    std::uint64_t checksum(int width, int height) const;

private:
    unsigned program_ = 0, vao_ = 0, buffer_ = 0;
    int extent_ = -1;
};
