#pragma once
// The whole picture comes out of black or white, or goes there, by a sixteenth each step, or faster.
#include "Engine/Renderer/Display/Display.hpp"

#include <algorithm>

namespace engine {

class Fade {
public:
    static constexpr int usual_speed = 256;  // a sixteenth in each step

    struct Way {
        int speed = usual_speed;
        int layers = Display::everything;
        bool keeps_others = false;  // see Display::begin_fade
    };

    explicit Fade(Display& display) : display_(display) {}

    void begin_in(Display::Shade from) { begin_in(from, Way{}); }
    void begin_in(Display::Shade from, Way way) { begin(from, Display::full, 0, way); }
    void begin_out(Display::Shade to) { begin_out(to, Way{}); }
    void begin_out(Display::Shade to, Way way) { begin(to, 0, Display::full, way); }
    // True when it has arrived. A picture that fades at the same time uses the same shade: then the faster one ends both.
    bool step() {
        const bool brighter = goal_ == 0;
        if (brighter ? display_.fade() <= goal_ : display_.fade() >= goal_) return true;
        strength_ += brighter ? -speed_ : speed_;
        const int now = std::clamp(strength_ >> 8, 0, Display::full);
        display_.set_fade(now);
        return now == goal_;
    }

private:
    void begin(Display::Shade shade, int strength, int goal, Way way) {
        speed_ = way.speed;
        strength_ = strength << 8;
        goal_ = goal;
        display_.begin_fade(shade, strength, way.layers, way.keeps_others);
    }

    Display& display_;
    int strength_ = 0;  // in 1/256 of a sixteenth
    int goal_ = 0;
    int speed_ = usual_speed;
};

}  // namespace engine
