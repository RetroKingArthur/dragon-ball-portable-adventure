#include "Game/Levels/Shocks.hpp"

#include "Game/Levels/Level.hpp"

namespace game {

struct LevelShake::Way {
    const char* name = "";
    int steps = 0;
    bool goes_on = false;
};

const LevelShake::Way& LevelShake::way(int strength) {
    static constexpr std::array<Way, 11> ways{{{},
                                               {.name = "weak", .steps = 8},
                                               {.name = "usual", .steps = 8},
                                               {.name = "strong", .steps = 9},
                                               {.name = "to-all-sides", .steps = 12},
                                               {.name = "usual", .steps = 14},
                                               {.name = "strong", .steps = 18},
                                               {.name = "to-all-sides", .steps = 24},
                                               {.name = "usual", .steps = 14, .goes_on = true},
                                               {.name = "strong", .steps = 18, .goes_on = true},
                                               {.name = "to-all-sides", .steps = 24, .goes_on = true}}};
    return ways.at(static_cast<std::size_t>(strength));
}

LevelShake::~LevelShake() { around_.level().shake_x = around_.level().shake_y = 0; }

void LevelShake::start(int strength) {
    if (strength == 0) return stop();
    if (strength < strength_) return;
    strength_ = strength;
    step_ = 0;
}

void LevelShake::stop() {
    strength_ = step_ = 0;
    around_.level().shake_x = around_.level().shake_y = 0;
    move_level({0, 0});
}

void LevelShake::move_level(Body::Pair by) {
    Level& level = around_.whole_level();
    for (const Layer layer : {Layer::front, Layer::middle, Layer::back}) {
        const bool stays_in_column = layer == Layer::back && around_.level().flags.flies;
        level.scroll(layer) = {stays_in_column ? level.scroll(layer).x : by.x, by.y};
    }
}

bool LevelShake::step(const Input&) {
    around_.level().shake_x = around_.level().shake_y = 0;
    if (strength_ == 0) return true;
    const Way& now = way(strength_);
    if (step_ >= now.steps) {
        if (!now.goes_on) {
            stop();
            return true;
        }
        step_ = 0;
    }
    const Body::Pair by = around_.data().shake(now.name).at(static_cast<std::size_t>(step_));
    around_.level().shake_x = static_cast<std::int16_t>(by.x);
    around_.level().shake_y = static_cast<std::int16_t>(by.y);
    move_level({-by.x, -by.y});
    ++step_;
    return true;
}

ScreenFlash::~ScreenFlash() { show_all(); }

void ScreenFlash::begin() {
    time_ = steps_.front().steps;
    around_.tools().display.set_backdrop(steps_.front().colour);
    hide(steps_.front().seen);
}

bool ScreenFlash::step(const Input&) {
    if (--time_ != 0) return true;
    const FlashStep& now = steps_.at(++now_);
    time_ = now.steps;
    if (now.seen == FlashStep::Seen::everything || time_ == 0) {
        show_all();
    } else {
        around_.tools().display.set_backdrop(now.colour);
        hide(now.seen);
    }
    return time_ != 0;
}

void ScreenFlash::hide(FlashStep::Seen seen) {
    engine::Display& display = around_.tools().display;
    if (seen == FlashStep::Seen::everything) return;
    display.hide_all();
    if (seen == FlashStep::Seen::nothing) return;
    display.show_sprites();
    display.show_background(0, true);
}

void ScreenFlash::show_all() {
    around_.tools().display.set_backdrop(0);
    around_.whole_level().show_layers();
    if (!around_.shows_nothing()) around_.tools().display.show_background(0, true);
}

bool StageStop::step(const Input&) {
    constexpr int time_of_slow_end = 120;
    const bool is_slow = how_ == How::slow || (how_ == How::stop_then_slow && left_ < time_of_slow_end);
    around_.level().flags.stop_everybody = !is_slow || around_.level().steps % 2 == 0;
    return --left_ >= 0;
}

}  // namespace game
