#include "Game/Talks/TalkSkip.hpp"

#include "Game/Talks/TalkEnd.hpp"

namespace game {

void TalkSkip::begin() {
    LevelState::Flags& flags = around_.level().flags;
    flags.shows_nothing = true;
    flags.is_over = false;
}

bool TalkSkip::step(const Input&) {
    constexpr int waits = 8;
    LevelState::Flags& flags = around_.level().flags;
    if (!flags.shows_nothing) return false;
    if (step_ < waits) {
        ++step_;
        return true;
    }
    if (!flags.is_over) return true;
    flags.shows_nothing = false;
    end_talk_();
    place_player();
    go_on();
    return false;
}

void TalkSkip::place_player() {
    PlayerState& me = player_.it();
    player_.reset();
    me.speed.x = 0;
    me.held = around_.buttons() & static_cast<std::uint16_t>(~key::directions);
    me.pressed = 0;
    player_.start(Act::watch_scene);
    if (const auto place = TalkData{around_.tools().assets, talk_}.after_skip) me.place = {place->x * 256, (place->y - (me.bottom - 8)) * 256};
}

void TalkSkip::go_on() {
    const TalkScript& script = talk_script(talk_);
    if (script.next_scene == TalkScript::none) return;
    constexpr int end_of_climb = 81;
    if (talk_ == end_of_climb) {
        player_.it().held = 0;
        around_.press(0);
        around_.level().flags.is_over = false;
    }
    leave_after_talk(around_, script);
}

}  // namespace game
