#pragma once
// The title: waits for a button; after a while the intro starts again.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/MenuSprites.hpp"

namespace game {

class Title final : public Screen {
public:
    using Shade = engine::Display::Shade;

    Title(const ScreenTools& tools, Shade from) : tools_(tools), layout_(tools.assets, "title"), fade_(tools.display), sprites_(tools), from_(from) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { first, fade_in, wait, pressed, fade_out, leave };

    void set_up();
    void show_picture();
    void wait(const Input& input);
    void blink_fast();
    void fade_out(bool to_intro);
    void leave();

    const ScreenTools& tools_;
    MenuLayout layout_;
    engine::Fade fade_;
    MenuSprites sprites_;
    Shade from_;
    State state_ = State::first;
    bool to_intro_ = false;
    int blink_ = 0;    // steps of the sign's blinking
    int pressed_ = 0;  // steps since the button
    engine::Sprite sign_;
    std::unique_ptr<Companion> background_;
    std::unique_ptr<Companion> picture_;
};

}  // namespace game
