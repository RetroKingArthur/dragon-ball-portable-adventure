#include "Game/Enemies/Demons/Imp.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr int jumps_up = 202;  // sounds
constexpr int comes_to_ground = 203;
}  // namespace

bool Imp::enter() {
    if (!appear({.name = "imp", .tiles = 36, .box = {-10, -8, 10, 10}, .first_hit_step = 11})) return false;
    if (place().colour == 1) {
        it().health = static_cast<std::int16_t>(it().health - 30);
        it().defence = static_cast<std::int8_t>(it().defence - 3);
    }
    if (it().variant == comes_near) {
        choose_coming();
    } else if (it().variant == flies_at_first) {
        begin_to_fly();
    } else {
        constexpr int usual_way = 96;
        it().own_time = static_cast<std::int16_t>(place().area.x != 0 || place().area.width != 0 ? 0 : it().ahead(usual_way));
        begin_to_wait();
    }
    be_safe_at_first();
    return true;
}

void Imp::choose_what_follows() {
    if (it().variant != comes_near) return choose();
    it().more().own_28 ? choose_near() : choose_coming();
}

void Imp::choose() {
    const int number = chance(16);
    const int attacks = !sees_player() ? 2 : it().level != 0 ? 10 : 8;
    switch (pick(number, {attacks, 5, 3, 1, 5})) {
        case 0: return begin_to_strike();
        case 1: return begin_to_wait();
        case 2: return begin_to_jump(Jump::straight_up);
        case 3: look_at_player(); return begin_to_jump(Jump::onto_him);
        case 4:
            if (!turns_at_ends(it().own_time)) it().flags.looks_left = chance(2) == 0;
            return begin_to_hop(false);
        default: return;
    }
}

void Imp::choose_coming() {
    constexpr int longest = 16;
    const int number = chance(16);
    look_at_player();
    if (it().sprite.x >= 33 && it().sprite.x <= 207 && (distance_x() < 0x4800 || ++it().charge > longest)) {
        it().more().own_28 = true;
        return choose_near();
    }
    int attacks = 1;
    if ((it().level != 0 || chance(2) != 0) && sees_player()) attacks = it().level != 0 ? 6 : 4;
    switch (pick(number, {attacks, 1, 10, 4})) {
        case 0: return begin_to_strike();
        case 1: return begin_to_wait();
        case 2: return begin_to_hop(false);
        case 3: return begin_to_jump(Jump::onto_him);
        default: return;
    }
}

void Imp::choose_near() {
    struct Shares {
        int attack, wait, hop, hop_back, onto_him, behind_him, straight_up, fly;
    };
    const int number = chance(16);
    const int distance = distance_x();
    look_at_player();
    Shares shares = distance < 0x3000 ? Shares{5, 3, 0, 2, 1, 3, 1, 1} : distance < 0x4800 ? Shares{1, 4, 1, 1, 2, 4, 3, 0} : Shares{1, 1, 5, 0, 4, 4, 4, 1};
    if (distance < 0x3000 && it().contact.wall_behind) {
        shares.behind_him = 5;
        shares.hop_back = 0;
    }
    if (sees_player()) shares.attack = it().level != 0 ? 8 : 6;
    switch (pick(number, {shares.attack, shares.wait, shares.hop, shares.hop_back, shares.onto_him, shares.behind_him, shares.straight_up, shares.fly})) {
        case 0: return begin_to_strike();
        case 1: return begin_to_wait();
        case 2: return begin_to_hop(false);
        case 3: return begin_to_hop(true);
        case 4: return begin_to_jump(Jump::onto_him);
        case 5: return begin_to_jump(Jump::behind_him);
        case 6: return begin_to_jump(Jump::straight_up);
        case 7: return begin_to_fly();
        default: return;
    }
}

void Imp::begin_to_wait() {
    weigh_as_usual();
    start(&Imp::wait, waits);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(48, 36, 24, 24));
}

void Imp::wait() {
    if (!stands()) return begin_to_fall();
    if (--it().timer != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(48, 36, 24, 24));
    choose_what_follows();
}

// Three times
void Imp::begin_to_hop(bool back) {
    set_weight(128, 0x480);
    start(&Imp::hop, hops);
    it().set_speed(0, 0);
    it().path_time = back ? 1 : 0;
    it().path_step = 2;
}

void Imp::hop() {
    constexpr int leaves_ground = 128;  // of the animation
    if (it().contact.wall_ahead) turn_round();
    if (it().step == has_hopped) {
        if (++it().timer > 4) choose_what_follows();
        return;
    }
    if (it().step == hops) {
        if (it().age == leaves_ground) {
            around_.play(jumps_up);
            it().flags.falls = true;
            const int speed = by_level(0x100, 0x120, 0x140, 0x180) + (still_comes() ? 128 : 0);
            go(it().path_time != 0 ? -speed : speed);
            it().speed.y = -0x280;
        }
        if (it().speed.y > 0) {
            it().flags.repeats = true;
            it().step = hops_on;
        }
    }
    if ((it().step == hops && it().age <= leaves_ground) || !stands()) return;
    it().set_speed(0, 0);
    it().step = has_hopped;
    it().flags.repeats = false;
    it().timer = 0;
    if (it().path_step == 0) return;
    --it().path_step;
    it().step = hops;
}

void Imp::begin_to_jump(Jump kind) {
    set_weight(128, 0x480);
    start(&Imp::jump, crouches);
    it().set_speed(0, 0);
    it().path_time = static_cast<std::uint8_t>(kind);
}

void Imp::jump_off(Jump kind) {
    it().step = jumps;
    it().flags.falls = true;
    it().speed.y = chance(2) != 0 ? -0x580 : -0x800;
    around_.play(jumps_up);
    if (kind != Jump::straight_up) {
        constexpr int behind = 0x4400;
        const int fastest = kind == Jump::onto_him ? 0x280 : 0x340;
        const int goal = opponent().place.x + (kind == Jump::onto_him ? 0 : it().ahead(behind));
        it().speed.x = static_cast<std::int16_t>(std::clamp<int>(static_cast<std::int16_t>((goal - it().place.x) >> 4), -fastest, fastest));
    }
    if (still_comes()) it().speed.x = static_cast<std::int16_t>(it().speed.x + 128);
    it().flags.repeats = true;
}

void Imp::jump() {
    const auto kind = static_cast<Jump>(it().path_time);
    if (it().contact.wall_ahead) turn_round();
    if (it().step == crouches) {
        if (ended()) jump_off(kind);
    } else if (it().step == jumps) {
        constexpr int looks_down = 24;
        if (kind == Jump::straight_up && ++it().path_step > looks_down) {
            it().path_step = 0;
            chance(1);  // the original asks for a number, which practically always says yes
            if (sees_player()) return begin_to_strike();
        }
        if (!stands()) return;
        it().set_speed(0, 0);
        it().step = has_landed;
        it().flags.repeats = false;
        around_.play(comes_to_ground);
    } else if (it().step == has_landed && ended()) {
        kind == Jump::onto_him ? begin_to_strike() : choose_what_follows();
    }
}

void Imp::begin_to_fall() {
    set_weight(128, 0x480);
    start(&Imp::jump, jumps);
    it().flags.falls = it().flags.repeats = true;
    it().set_speed(0, 0);
}

void Imp::begin_to_fly() {
    set_weight(0, 0x300);
    start(&Imp::fly, flies);
    look_at_player();
    it().flags.repeats = it().flags.falls = true;
    it().set_speed(0, stands() ? 0x400 : 0);
    it().set_acceleration(0, 0);
    it().path_time = 255;
    it().timer = static_cast<std::int16_t>(31 - chance(64));
}

void Imp::fly() {
    constexpr int fastest = 0x120;
    constexpr int flies_at_least = 20;
    look_at_player();
    const int beside = (it().timer + 90) * parts_of_pixel;
    const int away = it().flags.looks_left ? (opponent().place.x + beside - it().place.x) >> 8 : -((opponent().place.x - beside - it().place.x) >> 8);
    if (away > 4)
        go_faster(-24, fastest);
    else if (away < -4)
        go_faster(24, fastest);
    else
        slow_down(64);
    const int below = (opponent().place.y - 0x2000 - it().place.y) >> 8;
    it().acceleration.y = static_cast<std::int16_t>(below > 4 ? 0x100 : below < -4 ? -0x100 : 0);
    --it().path_time;
    const bool has_come = it().speed.x == 0 && it().acceleration.y == 0;
    if (it().path_time != 0 && !has_come && (it().path_time > 255 - flies_at_least || !stands())) return hover(2, 1);
    it().acceleration.y = 0;
    it().speed.y = 0;
    if (!stands()) return begin_to_fall();
    around_.play(comes_to_ground);
    it().more().own_28 ? choose_near() : choose_coming();
}

void Imp::begin_to_strike() {
    weigh_as_usual();
    start(&Imp::do_strikes, takes_a_swing);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(12, 10, 10, 8));
    it().count = static_cast<std::int16_t>(by_level(16, 12, 10, 8));
    if (!stands())
        it().timer = it().count = 1;
    else if (chance(2) != 0)
        it().path_step = it().level > 1 ? 2 : 1;  // so many more
}

void Imp::do_strikes() {
    if (!ended()) return;
    if (it().step == takes_a_swing) {
        if (--it().timer != 0) return;
        it().step = strikes;
        strike(101);
        around_.play(500);
    } else if (it().step == strikes) {
        if (!stands()) return begin_to_fall();
        it().step = stands_after;
        if (it().level == 0 || it().path_step == 0) return;
        --it().path_step;
        if (!it().flags.has_struck && chance(2) == 0) return;
        it().step = takes_a_swing;
        it().timer = 2;
    } else if (it().step == stands_after && --it().count == 0) {
        choose_what_follows();
    }
}

}  // namespace game
