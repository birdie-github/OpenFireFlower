#pragma once

#include "render/view.h"

class Renderer {
public:
    Renderer();
    ~Renderer();
    // EGL has already destroyed the context. Its names may belong to new objects.
    void contextLost() { program_ = vao_ = buffer_ = 0; }
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    int draw(const fireflower::render::View& view,
             const std::vector<fireflower::render::Instance>& lights, int width, int height,
             fireflower::Detail detail, bool ghosts);
    std::vector<unsigned char> read_pixels(int width, int height) const;
    std::uint64_t checksum(int width, int height) const;

private:
    std::vector<fireflower::render::Instance> sources_;
    unsigned program_ = 0, vao_ = 0, buffer_ = 0;
    int extent_ = -1;
};
