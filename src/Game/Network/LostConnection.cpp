#include "Game/Network/LostConnection.hpp"

#include "Game/Network/NetworkPlay.hpp"
#include "Game/Network/NetworkScreen.hpp"

namespace game {

void LostConnection::begin() {
    tools_.network->leave();
    tools_.display.clear_pictures();
    tools_.display.set_backdrop_black();
    text_ = sprites_.add(MenuLayout(tools_.assets, "link").sprite("lost"), MenuSprites::Colours::own);
    fade_.begin_in(engine::Display::Shade::black);
}

bool LostConnection::step(const Input& input) {
    constexpr int seen = 60;
    constexpr int round = 90;
    switch (state_) {
    case State::fade_in:
        if (fade_.step()) state_ = State::wait;
        break;
    case State::wait:
        if (blink_ < seen) sprites_.show(text_, 120, 80);
        blink_ = (blink_ + 1) % round;
        if (!input.pressed.has(Action::confirm) && !input.pressed.has(Action::pause)) break;
        fade_.begin_out(engine::Display::Shade::black);
        state_ = State::fade_out;
        break;
    case State::fade_out:
        if (fade_.step()) state_ = State::leave;
        break;
    case State::leave:
        tools_.stage.start(std::make_unique<NetworkScreen>(tools_, NetworkScreen::First::ways));
        return false;
    }
    return true;
}

}  // namespace game
