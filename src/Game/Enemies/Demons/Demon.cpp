#include "Game/Enemies/Demons/Demon.hpp"

#include "Engine/Core/Maths/Sine.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {

bool Demon::enter() {
    if (!appear({.name = "demon", .tiles = 64, .box = {-10, -8, 10, 18}, .first_hit_step = 12})) return false;
    if (it().variant == comes_near) {
        choose_coming();
    } else {
        it().own_time = static_cast<std::int16_t>(it().ahead(96));  // so far it goes from its place
        begin_to_wait();
    }
    be_safe_at_first();
    return true;
}

void Demon::choose_what_follows() {
    if (it().variant != comes_near) return choose();
    it().more().own_28 ? choose_near() : choose_coming();
}

void Demon::choose() {
    const int number = chance(16);
    if (it().more().own_28) return choose_near();
    const int x = it().place.x >> 8;
    const int first = std::min<int>(place().x, place().x + it().own_time);
    const int last = std::max<int>(place().x, place().x + it().own_time);
    const int to_the_left = x <= first ? 1 : x >= last ? 7 : 4;
    int attacks = 2;
    if (sees_opponent(-8, -24, 80, 48)) {
        if (it().variant == comes_once_it_sees_him) it().more().own_28 = true;
        attacks = it().level != 0 ? 8 : 4;
    }
    switch (pick(number, {attacks, 6, to_the_left, 8 - to_the_left})) {
        case 0: return attack();
        case 2: it().flags.looks_left = true; return begin_to_walk(1);
        case 3: it().flags.looks_left = false; return begin_to_walk(1);
        default: return begin_to_wait();
    }
}

void Demon::choose_coming() {
    constexpr int longest = 16;
    const int number = chance(16);
    look_at_player();
    if (it().sprite.x >= 33 && it().sprite.x <= 207 && (distance_x() < 0x6400 || ++it().own_time > longest)) {
        it().more().own_28 = true;
        return choose_near();
    }
    int attacks = 1;
    if ((it().level != 0 || chance(2) != 0) && sees_opponent(-8, -24, 80, 48)) attacks = it().level != 0 ? 6 : 4;
    switch (pick(number, {attacks, 1, 14})) {
        case 0: return attack();
        case 2: return turn_and_walk(3);
        default: return begin_to_wait();
    }
}

void Demon::choose_near() {
    struct Shares {
        int attack, wait, walk, back, step, step_back, far, far_back;
    };
    const int number = chance(16);
    const int distance = distance_x();
    look_at_player();
    Shares shares = distance < 0x3000 ? Shares{4, 3, 2, 3, 1, 1, 0, 2} : distance < 0x4800 ? Shares{4, 6, 1, 1, 2, 2, 0, 0} : Shares{3, 5, 3, 0, 2, 1, 2, 0};
    if (distance < 0x3000 && it().contact.wall_behind) shares = {4, 3, 5, 0, 2, 0, 2, 0};
    if (sees_opponent(-38, -24, 80, 48)) shares.attack += it().level != 0 ? 4 : 2;
    if (is_beside_screen()) shares = {0, 0, shares.walk + shares.back + shares.step_back + shares.far_back + shares.attack + shares.wait, 0, shares.step, 0, shares.far, 0};
    switch (pick(number, {shares.attack, shares.wait, shares.walk, shares.back, shares.step, shares.step_back, shares.far, shares.far_back})) {
        case 0: return attack();
        case 2: return turn_and_walk(2);
        case 3: return turn_and_walk(-2);
        case 4: return turn_and_walk(1);
        case 5: return turn_and_walk(-1);
        case 6: return turn_and_walk(3);
        case 7: return turn_and_walk(-3);
        default: return begin_to_wait();
    }
}

void Demon::attack() {
    const int number = chance(16);
    look_at_player();
    number < (distance_x() < 0x2800 ? 14 : 4) ? begin_to_strike() : begin_to_throw();
}

void Demon::begin_to_wait() {
    weigh_as_usual();
    start(&Demon::wait, waits);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(48, 36, 24, 24));
}

namespace {
constexpr int near = 0x3c00;  // there the time runs twice as fast
}

void Demon::wait() {
    if (!stands()) return begin_to_fall();
    it().speed.y = 0;
    it().timer = static_cast<std::int16_t>(it().timer - (distance_x() < near ? 2 : 1));
    if (it().timer >= 0) return;
    it().timer = static_cast<std::int16_t>(by_level(48, 36, 24, 24));
    choose_what_follows();
}

void Demon::begin_to_walk(int far) {
    start(&Demon::walk, far < 0 ? walks_back : walks);
    const int speed = by_level(0x160, 0x180, 0x1a0, 0x1b0);
    go(far < 0 ? -speed : speed);
    it().speed.y = 0;
    it().flags.repeats = true;
    it().timer = static_cast<std::int16_t>(std::abs(far) * 16);
}

void Demon::turn_and_walk(int far) {
    look_at_player();
    begin_to_walk(far);
}

void Demon::walk() {
    if (!stands()) return begin_to_fall();
    it().speed.y = 0;
    if (it().step == walks) {
        if (it().contact.wall_ahead) turn_round();
    } else if (it().contact.wall_behind) {
        it().timer = -1;
    }
    it().timer = static_cast<std::int16_t>(it().timer - (distance_x() < near ? 2 : 1));
    if (it().timer < 0) choose_what_follows();
}

void Demon::begin_to_fall() {
    weigh_as_usual();
    start(&Demon::fall, falls);
    it().flags.repeats = it().flags.falls = true;
    it().flags.never_falls = it().flags.is_still = false;
    it().set_speed(0, 0);
}

void Demon::fall() {
    if (it().step != falls || !stands()) return;
    it().set_speed(0, 0);
    it().flags.repeats = false;
    around_.play(203);
    choose_what_follows();
}

void Demon::guard() {
    start(&Demon::keep_guard, guards);
    it().flags.repeats = it().flags.guards = true;
    it().set_speed(0, 0);
    it().timer = 12;
    ++it().count;
    ++it().guarded;
}

void Demon::keep_guard() {
    constexpr int patience = 6;
    ++it().guard_memory;
    if (stands()) it().speed.y = 0;
    it().shake_x = static_cast<std::int8_t>(around_.data().shaking((16 - it().timer) >> 1));
    if (--it().timer != 0) return;
    it().flags.guards = false;
    it().shake_x = 0;
    if (it().guarded <= patience) return choose_what_follows();
    it().guard_memory = 0;
    it().stun = 0;
    begin_to_strike();
}

void Demon::begin_to_strike() {
    weigh_as_usual();
    start(&Demon::do_strikes, strikes);
    look_at_player();
    it().set_speed(0, 0);
    it().count = static_cast<std::int16_t>(by_level(32, 44, 46, 48));
    strike(125);
    around_.play(300);
}

void Demon::do_strikes() {
    if (stands()) it().speed.y = 0;
    if (it().step == strikes) {
        it().flags.repeats = false;
        if (!ended()) return;
        it().step = has_struck;
        it().more().stands_firm = false;
        return;
    }
    if (it().step != has_struck && it().step != looks_round) return;
    if (it().path_step < most_strikes()) {
        it().step = looks_round;
        it().flags.repeats = true;
        look_at_player();
        if (sees_opponent(-38, -24, 80, 48)) {
            const auto strikes_done = static_cast<std::uint8_t>(it().path_step + 1);
            begin_to_strike();
            it().path_step = strikes_done;
            if (it().path_step >= most_strikes()) it().count = 40;
            return;
        }
    } else {
        it().more().stands_firm = false;
        it().flags.repeats = false;
    }
    if (--it().count >= 0) return;
    it().more().stands_firm = false;
    (place().flags & ThingPlace::much_stronger) == 0 ? begin_to_wait() : choose_what_follows();
}

void Demon::begin_to_throw() {
    weigh_as_usual();
    start(&Demon::throw_fire, reaches_back);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(32, 24, 16, 16));
    it().count = static_cast<std::int16_t>(by_level(80, 88, 96, 96));
    if (it().level != 0 && chance(2) != 0) it().path_step = 2;  // so many more
}

void Demon::throw_fire() {
    constexpr int throws_now = 16;  // of the animation
    if (it().step == reaches_back) {
        if (!ended()) return;
        it().step = gathers;
        it().flags.repeats = true;
    } else if (it().step == gathers) {
        if (--it().timer != 0) return;
        it().step = throws;
        if (it().path_step == 0) it().flags.repeats = false;
        look_at_player();
    } else if (it().step == throws) {
        if (it().age == throws_now) {
            const int angle = chance(32);  // down
            const int speed = chance(256) + 0x280;
            const auto part = [speed](int at) { return speed * engine::sine_wave()[static_cast<std::size_t>(at)] >> 14; };
            around_.make(std::make_unique<DemonFire>(around_, it(), Body::Pair{part(angle + engine::full_turn / 4), part(angle)}));
            it().more().stands_firm = false;
        }
        if (!ended()) return;
        if (it().path_step != 0) {
            if (--it().path_step == 0) it().flags.repeats = false;
            return;
        }
        it().more().stands_firm = false;
        if (--it().count == 0) it().step = has_thrown;
    } else if (it().step == has_thrown && ended()) {
        it().more().stands_firm = false;
        choose_what_follows();
    }
}

bool DemonFire::enter() {
    begin_as_shot();
    const bool has_room = give_picture(4, {148, 8});
    strike(126);
    if (!has_room) return false;
    me().set_speed(me().ahead(speed_.x), speed_.y);
    me().flags.never_falls = me().flags.goes_through = me().flags.repeats = true;
    around_.play(414);
    return true;
}

void DemonFire::behave() {
    if (!me().contact.ground && !me().flags.has_struck) return;
    around_.shake(2);
    burst();
    me().flags.hidden = true;
}

}  // namespace game
