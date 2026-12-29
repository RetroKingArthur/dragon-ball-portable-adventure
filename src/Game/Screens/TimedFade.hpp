#pragma once
// The picture goes to black or white, or comes out of it, in so many steps. It runs beside a screen until it has arrived.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Screens/Screen.hpp"

namespace game {

class TimedFade final : public Screen {
public:
    enum class Way : bool { in, out };

    using Shade = engine::Display::Shade;

    TimedFade(engine::Display& display, Way way, int steps, Shade shade = Shade::black, int layers = engine::Display::everything)
        : display_(display), shade_(shade), layers_(layers), goal_(way == Way::in ? 0 : full), strength_((full - goal_) * parts), speed_((goal_ * parts - strength_) / steps), steps_left_(steps) {}

    void begin() override { display_.shade_layers(shade_, layers_, strength_ / parts); }
    bool step(const Input&) override {
        strength_ += speed_;
        const bool arrived = --steps_left_ == 0;
        display_.set_fade(arrived ? goal_ : strength_ / parts);
        return !arrived;
    }

private:
    static constexpr int full = engine::Display::full;
    static constexpr int parts = 256;

    engine::Display& display_;
    Shade shade_;
    int layers_;
    int goal_;
    int strength_;  // in 1/256 of a sixteenth
    int speed_;
    int steps_left_;
};

}  // namespace game
