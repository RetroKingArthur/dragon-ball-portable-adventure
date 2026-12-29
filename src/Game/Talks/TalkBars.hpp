#pragma once
// The bars above and below the picture during a talk. The box with the text is seen in front of them.
#include "Engine/Renderer/Display/Display.hpp"

namespace game {

class TalkBars {
public:
    static constexpr int height = 16;

    explicit TalkBars(engine::Display& display) : display_(display) {}

    enum class Begin : bool { gone, there };
    void open(Begin how, engine::Display::InBars seen) {
        lines_ = how == Begin::there ? height : 0;
        display_.open_bars(lines_, seen);
    }
    void draw() { display_.set_bars(lines_); }
    // One line more or less, without drawing it. True when they are there or have gone.
    bool come() { return (lines_ = lines_ < height ? lines_ + 1 : height) == height; }
    bool go() { return (lines_ = lines_ > 0 ? lines_ - 1 : 0) == 0; }
    void show(engine::Display::InBars seen) { display_.show_in_bars(seen); }
    // Until the next text begins the sprites disappear behind them
    void hide_sprites() {
        show(engine::Display::InBars::box);
        hides_sprites_ = true;
    }
    void show_sprites_again() {
        if (hides_sprites_) show(engine::Display::InBars::box_and_sprites);
        hides_sprites_ = false;
    }

private:
    engine::Display& display_;
    int lines_ = 0;
    bool hides_sprites_ = false;
};

}  // namespace game
