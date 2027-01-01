#pragma once

#include "render/view.h"

namespace fireflower {

class Playback {
public:
    explicit Playback(std::uint32_t seed) : seed_(seed) { restart(0); }
    void restart(int scene);
    void advance(double seconds);
    render::View frame(double aspect, std::vector<render::Instance>& lights) const;
    const Simulation& simulation() const { return show_ ? show_->simulation() : *fixture_; }
    int scene() const { return scene_; }
    std::uint64_t elapsed() const { return ticks_; }
    std::uint64_t dropped() const { return dropped_; }
    void toggle_low();
    Detail detail() const { return detail_; }
    bool ghosts = true;
    bool paused = false;
    bool hold = false;

private:
    void launch();
    std::uint32_t seed_;
    Detail detail_ = Detail::medium;
    int scene_ = 0;
    std::optional<Show> show_;
    std::optional<Simulation> fixture_;
    std::uint64_t ticks_ = 0, camera_ = 0, dropped_ = 0;
    double fraction_ = 0;
};

} // namespace fireflower
