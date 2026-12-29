#include "Game/Enemies/Wilds/Wolf.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {

bool Wolf::enter() {
    if (!appear({.name = "wolf", .tiles = 36, .box = {-10, -8, 10, 10}, .first_hit_step = 8})) return false;
    if (it().variant == walks_on)
        begin_to_walk(far);
    else if (it().variant == comes_near)
        begin_to_approach();
    else
        begin_to_wait();
    be_safe_at_first();
    return true;
}

// It looks at him only now and then
bool Wolf::wants_to_leap(int time, int mask) { return (time & mask) == 0 && (it().level != 0 || chance(2) != 0) && sees_opponent(0, -48, 120, 64); }

void Wolf::choose() {
    switch (pick(chance(16), {6, 3, 5, 2})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_leap();
        case 2: look_home(); return begin_to_walk(1);
        default: look_home(); return begin_to_walk(2);
    }
}

void Wolf::choose_near() {
    struct Shares {
        int wait, leap, walk, walk_far, back;
    };
    const int number = chance(16);
    const int distance = distance_x();
    look_at_player();
    Shares shares = distance < 0x3800 ? Shares{3, 0, 2, 0, 11} : distance < 0x5800 ? Shares{10, 2, 1, 0, 3} : Shares{5, 2, 9, 0, 0};
    if (is_beside_screen()) shares = {0, shares.leap, shares.walk + shares.wait, shares.back, 0};
    switch (pick(number, {shares.wait, shares.leap, shares.walk, shares.walk_far, shares.back})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_leap();
        case 2: return begin_to_walk(1);
        case 3: return begin_to_walk(2);
        case 4: return begin_to_walk(-1);
        default: return;
    }
}

void Wolf::choose_what_follows() {
    if (it().variant == walks_on) return begin_to_walk(far);
    if (it().variant != comes_near) return choose();
    if (it().more().own_28) return choose_near();
    begin_to_approach();
}

void Wolf::begin_to_wait() {
    start(&Wolf::wait, waits);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(24, 16, 12, 12));
    if (it().variant == stays) look_at_player();
}

void Wolf::wait() {
    if (!stands()) return begin_to_fall();
    if (wants_to_leap(it().timer, it().level != 0 || it().variant == stays ? 7 : 31)) return begin_to_leap();
    if (--it().timer != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(24, 16, 12, 12));
    if (it().variant == stays) return begin_to_wait();
    if (it().variant == walks_on) return choose();
    choose_what_follows();
}

// So many of its steps, or back if there are less than none
void Wolf::begin_to_walk(int times) {
    const bool back = times < 0;
    start(&Wolf::walk, back ? walks_back : walks);
    it().sprite.begin_again();
    it().speed.y = 0;
    go(back ? -0x100 : by_level(0x100, 0x160, 0x1a0, 0x1c0) + (is_beside_screen() ? 64 : 0));
    it().timer = static_cast<std::int16_t>(std::abs(times));
    if (it().timer > 1) it().flags.repeats = true;
}

void Wolf::walk() {
    if (!stands()) return begin_to_fall();
    if (it().step == walks && wants_to_leap(it().count, it().variant == walks_on ? 7 : it().level != 0 ? 15 : 31)) return begin_to_leap();
    ++it().count;
    if (it().contact.wall_ahead) turn_round();
    if (!ended()) return;
    if (--it().timer <= 0) return choose_what_follows();
    if (it().timer == 1) it().flags.repeats = false;
}

void Wolf::begin_to_approach() {
    start(&Wolf::approach, walks);
    look_at_player();
    it().flags.repeats = true;
    go(0x200);
    it().count = static_cast<std::int16_t>(0x5000 - chance(0x2000));
}

void Wolf::approach() {
    constexpr int longest = 90;
    if (!stands()) return begin_to_fall();
    if (it().contact.wall_ahead) turn_round();
    if (wants_to_leap(it().timer, 15)) {
        has_come();
        return begin_to_leap();
    }
    if (it().sprite.x < 33 || it().sprite.x > 207) return;
    if (distance_x() >= it().count && ++it().timer <= longest) return;
    has_come();
    begin_to_wait();
}

void Wolf::begin_to_leap() {
    start(&Wolf::leap, crouches);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(12, 8, 4, 2));
    it().count = static_cast<std::int16_t>(by_level(16, 8, 4, 2));
    strike(75);
}

void Wolf::land_when_down() {
    if (!stands()) return;
    it().set_speed(0, 0);
    it().step = has_landed;
    it().flags.repeats = false;
}

void Wolf::leap() {
    ends_strike_once_it_hit();
    if (it().step == crouches) {
        if (!ended() || --it().count != 0) return;
        around_.play(500);
        it().step = rises;
        it().flags.repeats = it().flags.falls = true;
        const bool is_near = distance_x() >> 8 < 56;
        go(is_near ? 0x140 : 0x200);
        it().speed.y = is_near ? -0x200 : -0x300;
    } else if (it().step == has_landed) {
        if (!ended() || --it().timer != 0) return;
        if (it().variant == comes_near || it().variant == stays) return begin_to_walk(-1);
        choose_what_follows();
    } else {
        if (it().step == rises && it().speed.y > -0x80) it().step = flies;
        if (it().step != comes_down && it().speed.y > 0x180) it().step = comes_down;
        land_when_down();
    }
}

void Wolf::begin_to_fall() {
    start(&Wolf::fall, comes_down);
    look_at_player();
    it().flags.falls = true;
    it().set_speed(0, 0);
    stop_striking();
}

void Wolf::fall() {
    if (it().step == comes_down) return land_when_down();
    if (!ended()) return;
    if (it().variant == stays) return begin_to_wait();
    choose_what_follows();
}

}  // namespace game
