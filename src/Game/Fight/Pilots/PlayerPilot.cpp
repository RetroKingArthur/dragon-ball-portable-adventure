#include "Game/Fight/Pilots/PlayerPilot.hpp"

#include "Game/Fight/Pilots/Orders.hpp"
#include "Game/Network/SharedSteps.hpp"

namespace game {

bool PlayerPilot::step(const Input& all) {
    if (!begins_) return true;
    const Input input = shared_ == nullptr ? all : shared_->input(static_cast<std::size_t>(side_));
    const Fighter& me = two_[static_cast<std::size_t>(side_)];
    const Fighter& other = two_[static_cast<std::size_t>(1 - side_)];
    const bool to_the_right = me.x == other.x ? me.looks_right : me.x < other.x;
    const Action forward = to_the_right ? Action::right : Action::left;
    const Action back = to_the_right ? Action::left : Action::right;

    orders_ = 0;
    read_shoulders(input);
    read_directions(input, forward, back);
    read_strike(input, forward, back);
    for (Echo* const echo : {&first_forward_, &first_back_, &after_up_, &last_way_left_, &charge_pressed_, &guard_pressed_}) echo->step();
    two_[static_cast<std::size_t>(side_)].orders = orders_;
    return true;
}

void PlayerPilot::read_shoulders(const Input& input) {
    constexpr int nearly_together = 5;
    const bool charges = input.held.has(Action::charge);
    const bool guards = input.pressed.has(Action::guard);
    if (charges)
        orders_ |= order::charge | (charged_ ? 0 : order::begin_charge);
    else if (input.released.has(Action::charge))
        orders_ |= order::let_go;
    charged_ = charges;
    if (charges && guards) {
        orders_ |= order::great_attack;
        charge_pressed_.end();
    }
    if (guards) {
        orders_ |= order::guard;
        guard_pressed_.start(nearly_together);
    }
    if (input.pressed.has(Action::charge)) charge_pressed_.start(nearly_together);
    if (!charge_pressed_.lasts() || !guard_pressed_.lasts()) return;
    orders_ |= order::great_attack;
    charge_pressed_.end();
    guard_pressed_.end();
}

void PlayerPilot::remember(Way way) {
    constexpr int steps = 5;
    last_way_ = way;
    last_way_left_.start(steps);
}

bool PlayerPilot::pressed_twice(Echo& first, int steps) {
    const bool again = first.lasts();
    if (again)
        first.end();
    else
        first.start(steps);
    return again;
}

void PlayerPilot::read_directions(const Input& input, Action forward, Action back) {
    constexpr int forward_steps = 30;
    constexpr int back_steps = 20;
    constexpr int up_steps = 15;
    if (input.held.has(forward))
        orders_ |= order::forward;
    else if (input.held.has(back))
        orders_ |= order::back;
    if (input.held.has(Action::jump)) orders_ |= order::keep_jumping;
    if (input.held.has(Action::up)) orders_ |= order::up;
    if (input.held.has(Action::down)) orders_ |= order::down;

    if (input.pressed.has(Action::up)) {
        orders_ |= order::begin_up;
        after_up_.start(up_steps);
        remember(Way::up);
    }
    if (input.pressed.has(Action::jump)) orders_ |= after_up_.lasts() ? order::jump_after_up : order::jump;
    if (input.pressed.has(Action::down)) remember(Way::down);
    if (input.pressed.has(forward)) {
        if (pressed_twice(first_forward_, forward_steps)) orders_ |= order::dash_forward;
        first_back_.end();
        remember(Way::forward);
    } else if (input.pressed.has(back)) {
        if (pressed_twice(first_back_, back_steps)) orders_ |= order::dash_back;
        first_forward_.end();
        remember(Way::back);
    }
}

void PlayerPilot::read_strike(const Input& input, Action forward, Action back) {
    if (!input.pressed.has(Action::attack)) return;
    const Way way = input.held.has(forward)        ? Way::forward
                    : input.held.has(back)         ? Way::back
                    : input.held.has(Action::up)   ? Way::up
                    : input.held.has(Action::down) ? Way::down
                    : last_way_left_.lasts()       ? last_way_
                                                   : Way::none;
    last_way_left_.end();
    orders_ |= order::strike;
    switch (way) {
        case Way::forward: orders_ |= order::strike_forward; break;
        case Way::back: orders_ |= order::strike_back; break;
        case Way::up: orders_ |= order::strike_up; break;
        case Way::down: orders_ |= order::strike_down; break;
        case Way::none: break;
    }
}

}  // namespace game
