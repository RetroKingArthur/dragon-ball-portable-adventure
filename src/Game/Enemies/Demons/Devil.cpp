#include "Game/Enemies/Demons/Devil.hpp"

#include "Game/Enemies/Demons/DevilRays.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/StrikeBits.hpp"

namespace game {
namespace {

constexpr int figure = 140;  // animations
constexpr int hops_sound = 202;
constexpr int swings_sound = 300;
constexpr int thrusts_sound = 301;
constexpr int gathers_sound = 310;
constexpr int sends_sound = 414;

}  // namespace

bool Devil::enter() {
    if (!come({.looks = "devil", .box = {-16, -16, 16, 17}, .first_hit_step = first_hit, .tiles = 121, .picture = {figure, 0}})) return false;
    it().more().flies = true;
    if (around_.level().mode.story) {
        begin_ray();
        it().own_time = 0;
    } else {
        begin_to_wait();
    }
    return true;
}

// He shows it from the next attack on until one has ended

void Devil::show_his_fury() {
    if (!is_furious() || it().more().own_30) return;
    show_fury("devil");
    it().more().own_30 = true;
}

void Devil::end_his_fury() {
    if (!it().more().own_30) return;
    it().more().own_30 = false;
    take_own_colours();
    end_fury();
}

void Devil::guard() {
    start(&Devil::hold_arms_up, holds_arms_up);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = 12;
    it().flags.guards = true;
    ++it().count;
    ++it().guarded;
}

void Devil::hold_arms_up() {
    ++it().guard_memory;
    if (it().timer == 10 && !around_.level().mode.is_easier && (it().guarded > 5 || is_weakened())) return strike_back();
    do_not_sink();
    it().shake_x = static_cast<std::int8_t>(around_.data().shaking((16 - it().timer) >> 1));
    if (--it().timer != 0) return;
    it().flags.guards = false;
    it().shake_x = 0;
    it().guarded > 2 ? strike_back() : choose();
}

void Devil::strike_back() {
    const int number = chance(16);
    const int distance = distance_x();
    it().more().own_28 = true;
    it().guard_memory = 0;
    if (it().level == 0) it().stun = 0;
    switch (distance < 0x2800 ? pick(number, {0, 5, 0, 11}) : distance < 0x5000 ? pick(number, {6, 6, 4, 1}) : pick(number, {2, 4, 10})) {
        case 0: return begin_to_jump(Then::hovers);
        case 1: return begin_to_jump(Then::dives);
        case 2: return begin_to_jump(Then::comes_down_on_him);
        case 3: return begin_to_thrust();
        default: return;
    }
}

void Devil::choose_attack() {
    struct Shares {
        int hover, dive, come_down, thrust, ray;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2800 ? Shares{0, 5, 0, 11, 1} : distance < 0x5000 ? Shares{6, 5, 3, 1, 3} : Shares{2, 4, 7, 0, 3};
    if (constexpr int often_enough = 2; it().own_time > often_enough) {
        shares.come_down += shares.ray;
        shares.ray = 0;
    }
    switch (pick(number, {shares.hover, shares.dive, shares.come_down, shares.thrust, shares.ray})) {
        case 0: return begin_to_jump(Then::hovers);
        case 1: return begin_to_jump(Then::dives);
        case 2: return begin_to_jump(Then::comes_down_on_him);
        case 3: return begin_to_thrust();
        case 4: return begin_ray();
        default: return;
    }
}

void Devil::choose() {
    struct Shares {
        int walk, walk_back, hop, hop_back, fly, attack;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x1800 ? Shares{0, 1, 1, 4, 2, 8} : distance < 0x5000 ? Shares{1, 2, 0, 4, 3, 6} : distance < 0xa000 ? Shares{4, 1, 3, 0, 3, 5} : Shares{3, 0, 6, 0, 4, 3};
    if (distance < 0x5000 && it().contact.wall_behind) {
        shares.hop = 6;
        shares.walk_back = shares.hop_back = 0;
    }
    switch (pick(number, {shares.walk, shares.walk_back, shares.hop, shares.hop_back, shares.fly, shares.attack})) {
        case 0: return begin_to_walk(true);
        case 1: return begin_to_walk(false);
        case 2: return begin_to_hop();
        case 3: return begin_to_hop_back();
        case 4: return begin_to_jump(Then::flies);
        case 5: return choose_attack();
        default: return;
    }
}

void Devil::choose_in_the_air() {
    constexpr int room = 0x3000;
    const int number = chance(16);
    const int x = opponent().place.x;
    const bool has_no_room = it().flags.looks_left ? x + room > it().limits[2] * parts_of_pixel : x - room < it().limits[0] * parts_of_pixel;
    switch (pick(number, {has_no_room ? 0 : it().contact.wall_behind ? 8 : 2, 3, 6, 5})) {
        case 0: it().path_time = 1; return;
        case 1: return begin_to_fall();
        case 2: return begin_to_hover();
        case 3: return begin_to_dive();
        default: return;
    }
}

void Devil::begin_to_wait() {
    weigh_as_usual();
    it().more().own_29 = false;
    end_his_fury();
    start(&Devil::wait, stands_there);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(32, 24, 20, 20));
    if (!stands()) return;
    if (it().level > 1 ? chance(2) != 0 : chance(is_weakened() ? 2 : 4) == 0) choose();
}

void Devil::wait() {
    if (!stands()) return begin_to_fall();
    if (--it().timer >= 0) return;
    look_at_player();
    it().timer = in_16_bits(by_level(32, 24, 20, 20));
    choose();
}

void Devil::begin_to_walk(bool ahead) {
    start(&Devil::walk, ahead ? walks : walks_back);
    look_at_player();
    it().speed.y = 0;
    go(ahead ? by_level(0x120, 0x120, 0x140, 0x140) : -0x100);
    it().timer = 1;
}

void Devil::walk() {
    if (!ended() && !it().contact.wall_ahead) return;
    it().timer = 0;
    choose();
}

void Devil::jump_off(int speed, int up) {
    it().flags.falls = it().flags.repeats = true;
    it().set_speed(it().ahead(speed), up);
    it().timer = 0;
    around_.play(hops_sound);
}

void Devil::begin_to_hop() {
    start(&Devil::hop, is_about_to_hop);
    look_at_player();
    if (it().contact.wall_behind) it().more().stands_firm = true;
}

void Devil::hop() {
    if (is_below_his_place()) {
        it().more().stands_firm = false;
        return begin_to_fly();
    }
    switch (it().step) {
        case is_about_to_hop: {
            if (++it().timer <= 2) return;
            it().step = hops;
            const int speed = chance(256) + 0x320;
            const int up = chance(64) - 0x180;
            dust(around_, it(), {8, 12});
            return jump_off(speed, up);
        }
        case hops:
            if (!stands()) return;
            it().set_speed(0, 0);
            it().step = has_hopped;
            it().flags.repeats = false;
            return;
        case has_hopped:
            if (++it().timer <= 2) return;
            it().more().stands_firm = false;
            return choose();
        default: return;
    }
}

void Devil::begin_to_hop_back() {
    start(&Devil::hop_back, is_about_to_hop_back);
    look_at_player();
}

void Devil::hop_back() {
    if (is_below_his_place()) return begin_to_fly();
    switch (it().step) {
        case is_about_to_hop_back: {
            if (++it().timer <= 2) return;
            it().step = hops_back;
            const int speed = chance(128) - 0x240;
            // The dust is on the other side
            it().flags.looks_left = !it().flags.looks_left;
            dust(around_, it(), {8, 12});
            it().flags.looks_left = !it().flags.looks_left;
            return jump_off(speed, -0x1c0);
        }
        case hops_back:
            if (!stands()) return;
            it().set_speed(0, 0);
            it().step = has_hopped_back;
            it().flags.repeats = false;
            return;
        case has_hopped_back:
            if (++it().timer > 2) choose();
            return;
        default: return;
    }
}

void Devil::begin_to_thrust() {
    const bool was_in_the_air = does(&Devil::jump);
    start(&Devil::thrust, aims_fork);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(14, 11, 8, 6));
    it().more().stands_firm = true;
    strike(82);
    if (!is_furious() || was_in_the_air) return;
    it().timer = in_16_bits(it().timer >> 1);
    show_his_fury();
}

void Devil::thrust() {
    if (it().step == aims_fork) {
        if (!ended() || --it().timer != 0) return;
        it().step = thrusts;
        if (it().level != 0 || is_furious()) look_at_player();
        around_.play(swings_sound);
        return;
    }
    if (it().step != thrusts) return;
    if (it().age == 240) {
        constexpr auto box = ThingState::strike_box;
        strike(82);
        it().push_x[box] = 0x1a0;
        it().push_y[box] = -0x1e0;
        it().extra_power[box] = in_16_bits(it().extra_power[box] + 16);
        it().does[box] |= strikes::hard;
        around_.play(thrusts_sound);
    }
    if (!ended()) return;
    end_his_fury();
    it().more().stands_firm = false;
    begin_to_wait();
}

void Devil::begin_ray() {
    start(&Devil::use_ray, lifts_hands);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(96, 72, 64, 64));
    it().more().stands_firm = true;
    ++it().own_time;
}

void Devil::use_ray() {
    switch (it().step) {
        case lifts_hands:
            if (++it().path_time <= 3) return;
            it().path_time = 0;
            it().step = gathers;
            it().flags.repeats = true;
            return;
        case gathers:
            if (it().timer % 8 == 0) around_.play(gathers_sound);
            if (--it().timer != 0) return;
            it().step = opens_hands;
            it().flags.repeats = false;
            return;
        case opens_hands: {
            if (!ended()) return;
            it().step = sends_ray;
            it().flags.repeats = true;
            const ThingState* const ray = around_.make(std::make_unique<DevilsRay>(around_, it()));
            it().target = ray == nullptr ? ThingName::nobody : around_.name_of(*ray);
            around_.play(sends_sound);
            return;
        }
        case sends_ray:
            if (++it().path_time <= 48 || it().target != ThingName::nobody) return;
            it().step = lowers_hands;
            it().flags.repeats = false;
            return;
        case lowers_hands:
            if (++it().path_time <= 3) return;
            it().more().stands_firm = false;
            return begin_to_wait();
        default: return;
    }
}

}  // namespace game
