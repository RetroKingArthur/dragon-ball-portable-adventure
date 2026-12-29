#include "Game/Enemies/Fighters/TurtleStudent.hpp"

#include "Game/Things/Pictures/Puff.hpp"

#include <algorithm>

namespace game {

void TurtleStudent::begin_to_wait() {
    stand_ready();
    start(&TurtleStudent::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(56, 28, 28, 28));
}

void TurtleStudent::wait() {
    if (stands())
        it().speed.y = 0;
    else
        begin_to_fall();  // the original goes on here all the same
    wait_nearby();
    if (--it().timer != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(56, 28, 28, 28));
    choose();
}

void TurtleStudent::begin_to_walk(int step, int speed) {
    start(&TurtleStudent::walk, step);
    look_at_player();
    it().speed.y = 0;
    go(speed);
    it().timer = 1;
}

void TurtleStudent::walk() {
    if (attacks_on_his_way()) return;
    if (!ended() && !it().contact.wall_ahead) return;
    --it().timer;
    choose();
}

void TurtleStudent::end_attack() {
    end_shown_fury();
    it().more().stands_firm = false;
    choose();
}

void TurtleStudent::strike_with(int number, int sound) {
    strike(number);
    around_.play(sound);
}

void TurtleStudent::leave_ground_by_hop(int speed, int up) {
    go(speed);
    it().speed.y = static_cast<std::int16_t>(-up);
    it().flags.falls = it().flags.repeats = true;
    // The dust flies away behind him
    const bool looks_left = it().flags.looks_left;
    it().flags.looks_left = looks_left != (speed < 0);
    dust(around_, it(), {8, 12});
    it().flags.looks_left = looks_left;
    around_.play(hops_up);
}

void TurtleStudent::hop() {
    if (it().step == hops || it().step == hops_back) {
        if (!stands()) return;
        it().set_speed(0, 0);
        ++it().step;
        it().flags.repeats = false;
    } else if (++it().timer > 2) {
        end_hop();
    }
}

void TurtleStudent::begin_to_jump(int which) {
    start(&TurtleStudent::jump, crouches);
    look_at_player();
    it().set_speed(0, 0);
    it().path_time = static_cast<std::uint8_t>(which);
}

void TurtleStudent::begin_to_fall() {
    start(&TurtleStudent::jump, comes_down);
    look_at_player();
    it().flags.falls = true;
    it().set_speed(0, 0);
    it().path_time = static_cast<std::uint8_t>(jump_when_he_falls());
}

void TurtleStudent::jump_towards(int fastest) {
    const auto way = static_cast<std::int16_t>((opponent().place.x - it().place.x) >> 5);
    it().speed.x = std::clamp(way, static_cast<std::int16_t>(-fastest), static_cast<std::int16_t>(fastest));
}

void TurtleStudent::steer_to_opponent(int near, int not_far) {
    constexpr int fastest = 0x250;
    if (distance_x() < near)
        go_faster(-28, fastest);
    else if (distance_x() < not_far)
        slow_down(20);
    else
        go_faster(28, fastest);
}

void TurtleStudent::jump() {
    if (it().step == crouches) {
        if (!ended()) return;
        leave_ground();
        it().flags.falls = it().flags.repeats = true;
        around_.play(leaps);
        it().step = rises;
        return;
    }
    if (it().step == has_landed) {
        it().speed.x = 0;
        if (!ended()) return;
        it().more().stands_firm = false;
        return choose();
    }
    if (it().step == rises && it().speed.y > -0x40) {
        it().step = turns_over;
        it().flags.repeats = it().flags.ended = false;
    }
    if (it().step == turns_over && ended()) {
        it().flags.repeats = true;
        it().step = comes_down;
    }
    if (!act_in_air() || !stands()) return;
    it().speed.x = 0;
    it().flags.repeats = false;
    it().step = has_landed;
    around_.play(comes_to_ground);
}

void TurtleStudent::end_kick_on_ground() {
    it().speed.y = 0;
    around_.play(comes_to_ground);
    end_attack();
}

void TurtleStudent::end_kick_in_air() {
    it().more().stands_firm = false;
    end_shown_fury();
    begin_to_fall();
}

void TurtleStudent::begin_to_send(WavePower power, int steps) {
    begin_attack(&TurtleStudent::send, gathers);
    it().speed.x = 0;
    it().speed.y = std::max<std::int16_t>(it().speed.y, -0x60);
    it().timer = static_cast<std::int16_t>(steps);
    power_ = power;
}

void TurtleStudent::send() {
    const auto next = [this](Step step, bool repeats) {
        it().step = static_cast<std::uint8_t>(step);
        it().flags.repeats = repeats;
    };
    switch (it().step) {
        case gathers:
            if (!ended()) return;
            next(holds, !turns_while_he_gathers());
            around_.make(std::make_unique<TurtleWaveLight>(around_, it(), power_));
            return;
        case holds:
            if (turns_while_he_gathers()) look_at_player();
            if (--it().timer == 0) next(lets_go, false);
            return;
        case lets_go:
            if (!ended()) return;
            next(sends, true);
            it().timer = power_ == WavePower::short_one ? 12 : 48;
            return;
        case sends:
            if (--it().timer == 0) next(has_sent, false);
            return;
        default:
            if (!ended()) return;
            end_shown_fury();
            it().more().stands_firm = false;
            begin_to_wait();
    }
}

}  // namespace game
