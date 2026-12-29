#include "Game/Opening/Logos.hpp"

namespace game {

Logos::Logos(const engine::Assets& assets, engine::Display& display, engine::sound::SoundMachine& sound)
    : assets_(assets), display_(display), sound_(sound) {
    const engine::Json table = assets.table("logos");
    for (const engine::Json& logo : table.list()) {
        const auto number = [&](const char* name) { return logo[name].whole(); };
        logos_.push_back({logo["picture"].text(), number("background"), number("palette"), number("x"), number("y"), number("fade_in"), number("fade_out"),
                          number("show"), number("pause")});
    }
}

void Logos::change_to(State state, int length) {
    state_ = state;
    time_ = 0;
    length_ = length;
}

void Logos::begin_logo() {
    const Logo& now = logo();
    display_.clear_map(now.background);
    display_.show(assets_.picture(now.picture), now.background, now.palette);
    display_.set_backdrop_black();
    display_.scroll(now.background, now.x, now.y);
    display_.darken(engine::Display::black);
    change_to(State::fade_in, now.fade_in);
}

void Logos::begin_fade_out() {
    display_.darken(0);
    change_to(State::fade_out, hurry_ ? logo().fade_out / 2 : logo().fade_out);
}

bool Logos::step(const Input& input) {
    if (number_ != 0 && (input.pressed.has(Action::confirm) || input.pressed.has(Action::back) || input.pressed.has(Action::pause))) hurry_ = true;
    ++time_;
    switch (state_) {
    case State::start:
        display_.begin_single_background();
        display_.darken(engine::Display::black);
        sound_.stop_all();
        state_ = State::first;
        break;
    case State::first:
        begin_logo();
        break;
    case State::fade_in:
        display_.darken(engine::Display::black - faded());
        if (time_ < length_) break;
        if (hurry_)
            begin_fade_out();
        else
            change_to(State::show, logo().show);
        break;
    case State::show:
        if (hurry_ || time_ >= length_) begin_fade_out();
        break;
    case State::fade_out:
        display_.darken(faded());
        if (time_ >= length_) change_to(State::pause, hurry_ ? logo().pause / 2 : logo().pause);
        break;
    case State::pause:
        if (time_ < length_) break;
        if (++number_ == logos_.size()) {
            state_ = State::end;
        } else {
            hurry_ = false;
            begin_logo();
        }
        break;
    case State::end:
        display_.end_effect();
        display_.clear_colours();
        return false;
    }
    return true;
}

}  // namespace game
