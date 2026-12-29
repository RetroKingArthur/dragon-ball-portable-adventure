#include "Game/Opening/OpeningFigures.hpp"

#include "Engine/Core/Maths/Sine.hpp"

namespace game {
namespace {

constexpr int parts = 0x10000;

}  // namespace

PassingNimbus::PassingNimbus(const ScreenTools& tools, const engine::Sprite& cloud, const engine::Sprite& trail, int background,
                             std::shared_ptr<const OpeningClock> clock)
    : tools_(tools), cloud_(cloud), trail_(trail), background_(background), clock_(std::move(clock)), x_(272 * 64) {}

void PassingNimbus::cut_off_at(int x) {
    constexpr int sprites = 0x1f;
    tools_.display.open_window(
        {.left = 0, .top = 0, .right = x, .bottom = 255, .inside = {}, .outside = {.layers = sprites & ~(1 << background_), .effects = true}});
}

void PassingNimbus::show_trail(int x) {
    constexpr int y = 80;
    trail_.x = static_cast<std::int16_t>(x);
    trail_.y = y;
    tools_.sprites.show(trail_);
}

void PassingNimbus::fly() {
    constexpr int speed = 608;
    constexpr int height = 80;
    constexpr int trail_width = 32;
    constexpr int name_is_covered = 71;
    x_ -= speed;
    const int x = x_ >> 6;
    if (x < -trail_width) {
        state_ = State::only_trail;
        tools_.display.close_window();
    }
    if (x >= 0 && x <= 255) {
        cut_off_at(x);
        if (x <= name_is_covered) tools_.display.show_background(background_, false);
    }
    cloud_.x = static_cast<std::int16_t>(x);
    cloud_.y = height;
    tools_.sprites.show(cloud_);
    for (int at = 240; at > x; at -= trail_width) show_trail(at);
}

bool PassingNimbus::step(const Input&) {
    constexpr int starts_after = 259;
    switch (state_) {
    case State::waits:
        if (clock_->time > starts_after) state_ = State::flies;
        break;
    case State::flies: fly(); break;
    case State::only_trail:
        for (int at = -32; at < 272; at += 32) show_trail(at);
        break;
    }
    return true;
}

SlidingPicture::SlidingPicture(engine::Display& display, int background, int from, int to, int steps)
    : display_(display), background_(background), steps_left_(steps), x_(from * parts), speed_(2 * (to - from) * parts / steps),
      slower_(-(2 * (to - from) * parts) / (steps * steps)) {}

bool SlidingPicture::step(const Input&) {
    speed_ += slower_;
    x_ += speed_;
    show();
    return --steps_left_ > 0;
}

BallCircle::BallCircle(const ScreenTools& tools, const Balls& sprites, std::shared_ptr<OpeningClock> clock, std::shared_ptr<bool> bursts)
    : tools_(tools), balls_(sprites), clock_(std::move(clock)), bursts_(std::move(bursts)) {}

void BallCircle::move() {
    constexpr int between = 146;
    constexpr int first = 110;
    constexpr int quarter = engine::full_turn / 4;
    constexpr int middle_x = 120;
    constexpr int middle_y = 80;
    turning_ += turning_grows_;
    angle_ = (angle_ + turning_) & (engine::full_turn * parts - 1);
    widening_ += widening_grows_;
    radius_ += widening_;
    int angle = angle_ / parts + first;
    for (engine::Sprite& ball : balls_) {
        const int now = angle % engine::full_turn;
        ball.x = static_cast<std::int16_t>((radius_ / parts * engine::sine(now + quarter) >> 14) + middle_x);
        ball.y = static_cast<std::int16_t>((radius_ / parts * engine::sine(now) >> 14) + middle_y);
        angle += between;
    }
}

void BallCircle::show() {
    for (const engine::Sprite& ball : balls_) tools_.sprites.show(ball);
}

bool BallCircle::step(const Input&) {
    constexpr int far = 200;
    constexpr int comes_closer = 146;
    constexpr int still_closer = 30;
    switch (state_) {
    case State::start:
        state_ = State::begin_to_come;
        return true;
    case State::begin_to_come:
        radius_ = far * parts;
        widening_ = -comes_closer * parts / clock_->left();
        state_ = State::come;
        return true;
    case State::come:
        move();
        if (clock_->take()) state_ = State::wait;
        break;
    case State::wait:
        if (clock_->take()) state_ = State::begin_to_turn;
        break;
    case State::begin_to_turn:
        turning_grows_ = 0xc000;
        widening_ = -still_closer * parts / clock_->left();
        state_ = State::turn;
        break;
    case State::turn:
        move();
        if (clock_->take()) state_ = State::burst;
        break;
    case State::burst:
        turning_ /= 4;
        turning_grows_ = -0x6000;
        widening_ = 0xbbbbb;
        widening_grows_ = 0x6000;
        *bursts_ = true;
        move();
        state_ = State::fly_apart;
        break;
    case State::fly_apart: move(); break;
    }
    show();
    return true;
}

bool GoWhite::step(const Input&) {
    constexpr int steps = 20;
    if (!skipping_->white) {
        if (!skipping_->can_begin) return true;
        display_.shade_layers(engine::Display::Shade::white, engine::Display::everything, 0);
        display_.let_effects_everywhere();
        skipping_->white = true;
        return true;
    }
    ++time_;
    display_.set_fade(time_ * engine::Display::full / steps);
    if (time_ < steps) return true;
    skipping_->over = true;
    return false;
}

}  // namespace game
