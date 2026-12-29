#include "Game/Ending/Flyers.hpp"

#include "Engine/Core/Maths/Sine.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int pixel = 0x10000;
constexpr int slow_push = 192;
constexpr int brake = 0x200;
constexpr int middle = 131;
constexpr int beyond_the_screen = 271;
constexpr int goal = 280;

}  // namespace

EndingFlyer::EndingFlyer(const ScreenTools& tools, const Route& route, const Pauses& pauses, std::shared_ptr<const bool> leaves)
    : tools_(tools), route_(route), pauses_(pauses), leaves_(std::move(leaves)), x_(route.x * pixel), y_(route.y * pixel), change_(route.first_change) {}

void EndingFlyer::animate(engine::Sprite& sprite) const {
    if (!tools_.animator.step(sprite)) sprite.running = engine::Sprite{}.running;
}

void EndingFlyer::show(engine::Sprite& sprite, int x, int y) const {
    sprite.x = static_cast<std::int16_t>(x);
    sprite.y = static_cast<std::int16_t>(y);
    tools_.sprites.show(sprite);
}

void EndingFlyer::wave() {
    wave_ = (wave_ + 1) % route_.wave_steps;
    y_ = engine::sine(wave_ * engine::full_turn / route_.wave_steps) * route_.wave_height + route_.y * pixel;
}

void EndingFlyer::move() {
    speed_ += faster_;
    x_ += speed_;
}

// It falls back, comes to rest, catches up, and rests again
void EndingFlyer::begin_change(std::size_t number) {
    constexpr int spread = 16;
    change_ = number;
    pause_ = pauses_[number];
    steps_ = 0;
    const int direction = number < changes / 2 ? 1 : -1;
    switch (number % (changes / 2)) {
    case 0:
        faster_ = speed_ = 0;
        pause_ += tools_.random.next_below(route_.rest_spread) - route_.rest_spread / 2;
        break;
    case 1: faster_ = -direction * route_.push; break;
    case 2:
        faster_ = 0;
        pause_ += tools_.random.next_below(spread) - (spread / 2 - 1);
        break;
    default: faster_ = direction * slow_push; break;
    }
}

void EndingFlyer::fly() {
    wave();
    if (++steps_ >= pause_) begin_change((change_ + 1) % changes);
    move();
    if (!*leaves_) return;
    if (speed_ != 0) faster_ = speed_ > 0 ? -brake : brake;
    steps_ = 0;
    state_ = State::stop;
}

void EndingFlyer::stop() {
    if (speed_ != 0) {
        const bool forward = speed_ > 0;
        speed_ += faster_;
        if (forward ? speed_ <= 0 : speed_ >= 0) speed_ = faster_ = 0;
        x_ += speed_;
    }
    if (route_.waves_always) wave();
    if (++steps_ < route_.waits_before_leaving) return;
    speed_ = 0;
    faster_ = (goal - x()) * pixel / route_.leaving;
    state_ = State::pass;
}

bool EndingFlyer::step(const Input&) {
    if (state_ == State::start) {
        state_ = State::wait;
        return true;
    }
    std::shift_right(trail_.begin(), trail_.end(), 1);
    trail_.front() = y();
    switch (state_) {
    case State::start: break;
    case State::wait:
        if (++steps_ < route_.starts_after) break;
        speed_ = route_.speed;
        faster_ = -route_.slower;
        steps_ = 0;
        state_ = State::come;
        break;
    case State::come:
        move();
        if (route_.waves_always) wave();
        if (++steps_ < route_.comes_for) break;
        speed_ = faster_ = steps_ = 0;
        pause_ = pauses_[change_] + route_.longer;
        state_ = State::fly;
        break;
    case State::fly: fly(); break;
    case State::stop: stop(); break;
    case State::pass:
        move();
        if (!in_right_half_ && x() > middle) {
            in_right_half_ = true;
            passed_middle();
        } else if (x() > beyond_the_screen) {
            state_ = State::gone;
        }
        break;
    case State::gone: break;
    }
    draw();
    return true;
}

const EndingFlyer::Route& NimbusRider::way_of_rider() {
    static constexpr Route route{.x = 28, .y = 62, .starts_after = 1, .speed = 0x82d8, .slower = 0x5d, .comes_for = 360, .first_change = 0, .longer = 0,
                                 .push = 0x180, .rest_spread = 0x400, .wave_steps = 180, .wave_height = 12, .waves_always = true,
                                 .waits_before_leaving = 130, .leaving = 7200};
    return route;
}

NimbusRider::NimbusRider(const ScreenTools& tools, const Sprites& sprites, const Surprise& surprise, const Pauses& pauses, std::shared_ptr<const bool> leaves)
    : EndingFlyer(tools, way_of_rider(), pauses, std::move(leaves)), sprites_(sprites), surprise_(surprise) {}

void NimbusRider::passed_middle() {
    sprites_.rider.animation = surprise_.once;
    is_surprised_ = true;
}

void NimbusRider::draw() {
    constexpr int above_the_cloud = 20;
    constexpr int trail_begins = -40;
    constexpr int trail_width = 32;
    animate(sprites_.cloud);
    show(sprites_.cloud, x(), y());
    if (!is_surprised_) {
        animate(sprites_.rider);
    } else if (!tools().animator.step(sprites_.rider)) {
        sprites_.rider.animation = surprise_.after;
        is_surprised_ = false;
    }
    show(sprites_.rider, x(), y() - above_the_cloud);
    animate(sprites_.trail);
    std::size_t before = 0;
    for (int at = x() + trail_begins; at > -trail_width; at -= trail_width) show(sprites_.trail, at, height_before(before++));
}

const EndingFlyer::Route& FarFlyer::way_of_far_flyer() {
    static constexpr Route route{.x = -20, .y = 24, .starts_after = 160, .speed = 0xb17e, .slower = 0x12e, .comes_for = 150, .first_change = 4, .longer = 60,
                                 .push = 0x120, .rest_spread = 0x200, .wave_steps = 450, .wave_height = 8, .waves_always = false,
                                 .waits_before_leaving = 170, .leaving = 6050};
    return route;
}

FarFlyer::FarFlyer(const ScreenTools& tools, const engine::Sprite& figure, const engine::Sprite& trail, int trail_x, const Pauses& pauses,
             std::shared_ptr<const bool> leaves)
    : EndingFlyer(tools, way_of_far_flyer(), pauses, std::move(leaves)), figure_(figure), trail_(trail), trail_x_(trail_x) {}

void FarFlyer::draw() {
    constexpr int trail_width = 16;
    animate(figure_);
    show(figure_, x(), y());
    animate(trail_);
    std::size_t before = 0;
    for (int at = x() + trail_x_; at > -trail_width; at -= trail_width) show(trail_, at, height_before(before++));
}

}  // namespace game
