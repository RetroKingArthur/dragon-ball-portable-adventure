#include "Game/Ending/EndingPictures.hpp"

namespace game {
namespace {

constexpr int background = 1;
constexpr int behind = 0b1001;  // the names and the sky
constexpr int palette = 10;
constexpr int steps_to_come = 30;
constexpr int steps_to_stay = 180;
constexpr int pause_after = 55;
constexpr int parts = 256;
constexpr int most = 6;  // sixteenths of the picture
constexpr int change = most * parts / steps_to_come;

}  // namespace

EndingPictures::EndingPictures(const ScreenTools& tools, const engine::Json& list, std::shared_ptr<bool> over) : tools_(tools), over_(std::move(over)) {
    for (const engine::Json& entry : list.list()) {
        const auto& place = entry["place"].list();
        entries_.push_back({entry["picture"].text(), entry["row"].whole(), entry["mirrored"].yes(), place.at(0).whole(), place.at(1).whole()});
    }
}

void EndingPictures::load(const Entry& entry) {
    engine::Picture picture = tools_.assets.picture(entry.picture);
    if (entry.mirrored) picture.mirror();
    picture.set_palette(palette);
    picture.keep_colours(entry.row, 1);
    tools_.display.show(picture, background, palette);
    tools_.display.set_backdrop_black();
}

void EndingPictures::set_strength(int strength) {
    strength_ = strength;
    const int front = strength / parts;
    tools_.display.set_mix({front, engine::Display::full - front});
}

void EndingPictures::change_to(State state, int steps) {
    state_ = state;
    steps_left_ = steps;
}

bool EndingPictures::step(const Input&) {
    const bool last_step = --steps_left_ <= 0;
    // The sky moves the backgrounds in every step, this one too
    if (state_ >= State::load && state_ < State::pause) tools_.display.scroll(background, -entries_[number_].x, -entries_[number_].y);
    switch (state_) {
    case State::start:
        tools_.display.mix_layers(1 << background, behind, {0, engine::Display::full});
        state_ = State::load;
        break;
    case State::load:
        load(entries_[number_]);
        strength_ = 0;
        change_to(State::come, steps_to_come);
        break;
    case State::come:
        set_strength(last_step ? most * parts : strength_ + change);
        if (last_step) change_to(State::stay, steps_to_stay);
        break;
    case State::stay:
        if (!last_step) break;
        if (number_ + 1 == entries_.size()) *over_ = true;
        change_to(State::go, steps_to_come);
        break;
    case State::go:
        set_strength(last_step ? 0 : strength_ - change);
        if (last_step) change_to(State::pause, pause_after);
        break;
    case State::pause:
        if (last_step) state_ = ++number_ == entries_.size() ? State::end : State::load;
        break;
    case State::end:
        tools_.display.set_mix({});
        tools_.display.show_background(background, false);
        return false;
    }
    return true;
}

}  // namespace game
