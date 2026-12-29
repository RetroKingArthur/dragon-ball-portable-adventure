#include "Game/WorldMap/NewPlace.hpp"

#include <cstdlib>

namespace game {
namespace {

using Part = MapView::Part;
constexpr int steps_to_brighten = 30;
constexpr int steps_to_look_there = 30;
constexpr int pixel = 256;
constexpr int bump_sound = 200;
constexpr int uncover_sound = 400;
constexpr int dot_sound = 100;

}  // namespace

NewPlace::NewPlace(const ScreenTools& tools, const MapData& data, MapTravel& travel, MapView& view, bool is_something_new)
    : tools_(tools), data_(data), travel_(travel), view_(view), is_something_new_(is_something_new) {}

void NewPlace::draw_with_name() { view_.draw({is_known_ ? Part::next_place : Part::unknown_place, Part::name, Part::places, Part::figure}); }
void NewPlace::draw_without_name() { view_.draw({is_known_ ? Part::next_place : Part::unknown_place, Part::places, Part::figure}); }

void NewPlace::start() {
    is_known_ = !is_something_new_ || (travel_.to_place && travel_.place > *travel_.to_place);
    if (is_something_new_) view_.hide_new_path();
    travel_.figure.stand_at(data_.place(travel_.place).at);
    view_.look_at_figure();
    view_.scroll();
    view_.set_name(data_.place(travel_.place).name);
    change_to(State::brighten);
}

void NewPlace::brighten() {
    ++time_;
    tools_.display.set_fade(engine::Display::full - time_ * engine::Display::full / steps_to_brighten);
    if (time_ < steps_to_brighten) {
        view_.scroll();
        draw_with_name();
        return;
    }
    tools_.display.end_effect();
    if (is_something_new_ && !data_.progress(travel_.row).next) {  // the story is over
        travel_.to_place = travel_.place;
        is_something_new_ = false;
        change_to(State::end);
        view_.draw({Part::name, Part::places, Part::figure});
        return;
    }
    can_be_skipped_ = is_something_new_;
    change_to(is_something_new_ ? State::wait_with_name : State::end);
    view_.scroll();
    draw_with_name();
}

void NewPlace::look_there() {
    const MapPoint from = data_.place(travel_.place).at;
    const MapPoint to = data_.place(*travel_.to_place).at;
    const MapPoint middle{(from.x + to.x) >> 1, (from.y + to.y) >> 1};
    const MapPoint speed{(middle.x - from.x) * pixel / steps_to_look_there, (middle.y - from.y) * pixel / steps_to_look_there};
    view_.look_at({from.x + (speed.x * time_ >> 8), from.y + (speed.y * time_ >> 8)});
    if (time_ == steps_to_look_there) view_.look_at(middle);
    view_.scroll();
    draw_without_name();
    if (time_++ == steps_to_look_there) change_to(is_known_ ? State::begin_path : State::begin_fall);
}

void NewPlace::begin_fall() {
    bounces_ = 0;
    height_ = 0;
    speed_ = -3 * pixel;
    tools_.sound.start_effect(bump_sound);
    view_.scroll();
    view_.draw({Part::places, Part::unknown_place, Part::figure});
    change_to(State::fall);
}

// It jumps twice, the second time higher
void NewPlace::fall() {
    constexpr int gravity = pixel / 4;
    speed_ += gravity;
    height_ += speed_;
    if (height_ >= 0) {
        height_ = 0;
        if (++bounces_ == 1) {
            tools_.sound.start_effect(bump_sound);
            speed_ = -4 * pixel;
        } else {
            change_to(State::begin_uncover);
        }
    }
    view_.set_fall(height_ >> 8);
    view_.scroll();
    view_.draw({Part::places, Part::fallen_place, Part::figure});
}

void NewPlace::begin_uncover() {
    view_.begin_to_uncover();
    tools_.sound.start_effect(uncover_sound);
    view_.scroll();
    view_.draw({Part::places, Part::unknown_place, Part::figure});
    change_to(State::uncover);
}

void NewPlace::begin_path() {
    way_ = data_.way(travel_.place, *travel_.to_place);
    const MapPath& path = data_.path(way_->path);
    const int last = static_cast<int>(path.points.size()) - 1;
    path_ = way_->forward ? MapView::DrawnPath{&path, 0, 0} : MapView::DrawnPath{&path, last, last};
    view_.scroll();
    view_.draw({Part::places, Part::next_place, Part::figure});
    change_to(State::path);
}

void NewPlace::draw_path_further() {
    constexpr int steps_for_a_dot = 8;
    if (++time_ == steps_for_a_dot) {
        time_ = 0;
        const bool complete = way_->forward ? ++path_.last >= static_cast<int>(path_.path->points.size()) - 1 : --path_.first <= 0;
        if (complete) change_to(State::wait_with_path);
        tools_.sound.start_effect(dot_sound);
    }
    view_.set_path(path_);
}

void NewPlace::walk() {
    if (travel_.figure.step()) {
        travel_.place = *travel_.to_place;
        change_to(State::end);
    }
    // In each direction the screen follows only when the figure is nearer to its goal than to where it comes from
    const MapPoint from = data_.place(travel_.place).at;
    const MapPoint to = data_.place(*travel_.to_place).at;
    const MapPoint figure = travel_.figure.at();
    MapPoint middle = view_.middle();
    if (std::abs(figure.x - from.x) > std::abs(figure.x - to.x)) middle.x = figure.x;
    if (std::abs(figure.y - from.y) > std::abs(figure.y - to.y)) middle.y = figure.y;
    view_.look_at(middle);
}

void NewPlace::end() {
    tools_.display.end_effect();
    view_.set_name(data_.place(travel_.place).name);
    travel_.figure.stand_at(data_.place(travel_.place).at);
    view_.look_at_figure();
    view_.stop_hiding();
    view_.scroll();
    view_.draw({is_something_new_ ? Part::path : Part::name, Part::places, Part::next_place, Part::figure});
}

bool NewPlace::step(const Input& input) {
    if (can_be_skipped_ && (input.pressed.has(Action::confirm) || input.pressed.has(Action::back))) {
        travel_.place = *travel_.to_place;
        is_something_new_ = false;
        change_to(State::end);
    }
    const auto draw_with_path = [this] {
        view_.scroll();
        view_.draw({Part::places, Part::path, Part::next_place, Part::figure});
    };
    constexpr int steps_to_wait = 31;
    constexpr int steps_to_uncover = 40;
    switch (state_) {
    case State::start: start(); break;
    case State::brighten: brighten(); break;
    case State::wait_with_name:
        view_.scroll();
        draw_with_name();
        change_to(State::wait);
        break;
    case State::wait:
        view_.scroll();
        draw_without_name();
        if (++time_ == steps_to_wait) change_to(State::look_there);
        break;
    case State::look_there: look_there(); break;
    case State::begin_fall: begin_fall(); break;
    case State::fall: fall(); break;
    case State::begin_uncover: begin_uncover(); break;
    case State::uncover:
        view_.uncover(++time_);
        if (view_.draw_flash()) state_ = State::finish_uncover;
        view_.scroll();
        view_.draw({Part::places, Part::next_place, Part::figure});
        break;
    case State::finish_uncover:
        view_.uncover(++time_);
        if (time_ >= steps_to_uncover) {
            view_.load_third_mark();  // nothing shows it now
            change_to(State::begin_path);
        }
        view_.scroll();
        view_.draw({Part::places, Part::next_place, Part::figure});
        break;
    case State::begin_path: begin_path(); break;
    case State::path:
        draw_path_further();
        draw_with_path();
        break;
    case State::wait_with_path: {
        constexpr int steps_before_walk = 7;
        if (++time_ == steps_before_walk) change_to(State::begin_walk);
        draw_with_path();
        break;
    }
    case State::begin_walk: {
        constexpr int steps_to_path = 12;
        travel_.choice = 0;
        travel_.figure.stand_at(data_.place(travel_.place).at);
        travel_.figure.start(data_.path(way_->path), way_->forward, data_.place(*travel_.to_place).at, steps_to_path);
        view_.let_figure_walk(way_->mirrored);
        draw_with_path();
        change_to(State::walk);
        break;
    }
    case State::walk:
        walk();
        draw_with_path();
        break;
    case State::end: end(); return false;
    }
    return true;
}

}  // namespace game
