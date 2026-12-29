#include "Game/Enemies/Fighters/Giran.hpp"

#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr int jumps_up = 200;  // sounds
constexpr int hops_up = 202;
constexpr int comes_to_ground = 203;
constexpr int swings = 300;
}  // namespace

bool Giran::enter() {
    set_up();
    use_looks("giran");
    it().power = static_cast<std::int8_t>(it().power + 10);
    look_at_player();
    it().set_box({-22, -10, 22, 12});
    it().first_hit_step = 61;
    if (!give_picture(96, {31, 0}, Colours::own)) return false;
    it().more().keeps_being_hit = true;
    it().flags.stays_when_far = true;
    begin_to_wait();
    return true;
}

void Giran::choose() {
    struct Shares {
        int wait, walk, hop, run, hop_back, jump, jump_away, near;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2000   ? Shares{0, 0, 0, 0, 5, 1, 2, 8}
                    : distance < 0x5000 ? Shares{2, 1, 0, 0, 2, 2, 2, 6}
                    : distance < 0x7800 ? Shares{2, 4, 0, 4, 1, 2, 5, 5}
                                        : Shares{0, 2, 3, 4, 0, 3, 5, 4};
    if (distance < 0x2000 && it().contact.wall_behind) shares = {0, 0, 7, 0, 0, 1, 0, 8};
    switch (pick(number, {shares.wait, shares.walk, shares.hop, shares.run, shares.hop_back, shares.jump, shares.jump_away, shares.near})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_walk();
        case 2: return begin_to_hop();
        case 3: return begin_to_run();
        case 4: return begin_to_hop_back();
        case 5: return begin_to_jump(Jump::onto_him);
        case 6: return begin_to_jump(Jump::away);
        case 7: return choose_near();
        default: return;  // he goes on
    }
}

void Giran::choose_near() {
    struct Shares {
        int combo, run, hop_off, jump;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2000 ? Shares{7, 0, 3, 3} : distance < 0x5000 ? Shares{6, 2, 2, 3} : Shares{3, 4, 0, 3};
    if (does(&Giran::hop)) shares.combo += std::exchange(shares.hop_off, 0);
    switch (pick(number, {shares.combo, shares.run, shares.hop_off, shares.jump})) {
        case 0: return begin_combo();
        case 1: return begin_to_run();
        case 2: return hop_off();
        case 3: return begin_to_jump(Jump::onto_him);
        default: return;
    }
}

void Giran::begin_to(void (Giran::*what)(), Step step) {
    start(what, step);
    look_at_player();
    it().set_speed(0, 0);
}

void Giran::end_attack() {
    it().more().stands_firm = false;
    choose();
}

void Giran::begin_to_wait() {
    set_weight(50, 0x3a0);
    begin_to(&Giran::wait, waits);
    it().flags.repeats = true;
    it().timer = static_cast<std::int16_t>(by_level(56, 28, 28, 28));
}

void Giran::wait() {
    if (stands())
        it().speed.y = 0;
    else
        begin_to_fall();
    if (it().timer % 8 == 0 && chance(2) != 0 && sees_opponent(-32, -40, 72, 88)) it().timer = 1;
    if (--it().timer != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(56, 28, 28, 28));
    choose();
}

void Giran::begin_to_walk() {
    begin_to(&Giran::count_steps, walks);
    go(by_level(0x100, 0x110, 0x118, 0x120));
    it().timer = 1;
}

void Giran::count_steps() {
    if (!ended()) return;
    if (--it().timer <= 0) return end_attack();
    if (it().timer == 1) it().flags.repeats = false;
}

void Giran::begin_to_run() {
    begin_to(&Giran::run, runs);
    go(by_level(0x300, 0x300, 0x320, 0x320));
    it().sprite.speed = 24;
    it().timer = 3;
    it().flags.repeats = true;
}

void Giran::run() {
    if (sees_opponent(-12, -24, 56, 40)) return choose_near();
    if (it().count++ % 8 == 0) around_.shake(1);
    count_steps();
}

void Giran::begin_to_hop() {
    begin_to(&Giran::hop, hops);
    go(chance(256) + 0x240);
    it().speed.y = -0x1a0;
    it().flags.falls = it().flags.repeats = true;
    dust(around_, it(), {8, 12});
    around_.play(hops_up);
}

void Giran::begin_to_hop_back() {
    begin_to(&Giran::hop, hops_back);
    it().speed.y = -0x1a0;
    jump_back(chance(256) + 0x240);
}

void Giran::jump_back(int speed) {
    go(-speed);
    it().flags.falls = it().flags.repeats = true;
    it().flags.looks_left = !it().flags.looks_left;
    dust(around_, it(), {8, 12});
    it().flags.looks_left = !it().flags.looks_left;
    around_.play(hops_up);
}

// To strike right after it
void Giran::hop_off() {
    begin_to(&Giran::hop, hops_back);
    it().speed.y = -0x120;
    it().contact = {};
    it().count = 1;
    jump_back(chance(256) + 0x1a0);
}

void Giran::hop() {
    if (it().step == hops || it().step == hops_back) {
        if (!stands()) return;
        it().set_speed(0, 0);
        ++it().step;
        it().flags.repeats = false;
    } else if (++it().timer > 2) {
        it().more().stands_firm = false;
        it().count != 0 ? choose_near() : choose();
    }
}

void Giran::begin_to_jump(Jump kind) {
    const bool was_in_combo = does(&Giran::do_combo);
    begin_to(&Giran::jump, crouches);
    it().path_time = static_cast<std::uint8_t>(kind);
    it().path_step = static_cast<std::uint8_t>(chance(16));
    it().count = was_in_combo ? 1 : 0;
}

void Giran::begin_to_fall() {
    begin_to(&Giran::jump, comes_down);
    it().flags.falls = true;
}

void Giran::jump_off() {
    const int fastest = by_level(0x1a0, 0x1d0, 0x1f0, 0x200);
    it().speed.x = 0;
    it().speed.y = chance(4) != 0 || it().count != 0 ? -0x480 : -0x360;
    if (static_cast<Jump>(it().path_time) == Jump::onto_him)
        it().speed.x = static_cast<std::int16_t>(std::clamp<int>(static_cast<std::int16_t>((opponent().place.x - it().place.x) >> 5), -fastest, fastest));
    else
        go(-fastest);
    it().flags.falls = it().flags.repeats = true;
    it().step = jumps;
    around_.play(jumps_up);
}

// So that he comes down a little beside him
void Giran::steer() {
    constexpr int fastest = 0x250;
    const int distance = distance_x();
    if (distance < 0x1800)
        go_faster(-28, fastest);
    else if (distance < 0x3000)
        slow_down(20);
    else
        go_faster(28, fastest);
}

bool Giran::begin_to_kick() {
    if (++it().timer <= 8 || ++it().path_step % 2 != 0) return false;
    if (sees_opponent(-12, -8, 48, 48)) {
        begin_to_kick_down();
        return true;
    }
    if (!sees_opponent(-12, -24, 56, 40)) return false;
    weigh_as_usual();
    begin_to(&Giran::kick, kicks);
    strike(133);
    std::int16_t& power = it().extra_power[ThingState::strike_box];
    power = static_cast<std::int16_t>(power + 20);
    around_.play(swings);
    return true;
}

void Giran::jump() {
    if (it().step == crouches) {
        if (ended()) jump_off();
        return;
    }
    if (it().step == has_landed) {
        it().speed.x = 0;
        if (ended()) end_attack();
        return;
    }
    if (it().step == jumps && it().speed.y > -64) {
        it().step = rises;
        it().flags.repeats = it().flags.ended = false;
    }
    if (it().step == rises && ended()) {
        it().flags.repeats = true;
        it().step = comes_down;
    }
    if (static_cast<Jump>(it().path_time) == Jump::onto_him) steer();
    if (begin_to_kick()) return;
    if (!stands()) return;
    it().speed.x = 0;
    it().flags.repeats = false;
    it().step = has_landed;
    around_.play(comes_to_ground);
}

void Giran::kick() {
    if (stands()) {
        it().speed.y = 0;
        around_.play(comes_to_ground);
        return end_attack();
    }
    if (does(&Giran::kick) && it().timer == 0 && it().flags.has_struck) {
        it().timer = 1;
        if (chance(2) != 0) return begin_to_kick_down();
    }
    if (!ended()) return;
    it().more().stands_firm = false;
    begin_to_fall();
}

void Giran::fling_with(int x, int y) {
    it().push_x[ThingState::strike_box] = static_cast<std::int16_t>(x);
    it().push_y[ThingState::strike_box] = static_cast<std::int16_t>(y);
    constexpr std::uint32_t sends_higher = 0x400000;
    it().does[ThingState::strike_box] |= strikes::hard | strikes::shakes_level | sends_higher;
}

void Giran::begin_to_kick_down() {
    weigh_as_usual();
    begin_to(&Giran::kick_down, kicks_down);
    strike(133);
    std::int16_t& power = it().extra_power[ThingState::strike_box];
    power = static_cast<std::int16_t>(power + 10);
    fling_with(0x350, -0x2a0);
    around_.play(swings);
}

void Giran::kick_down() { kick(); }

void Giran::begin_combo() {
    weigh_as_usual();
    begin_to(&Giran::do_combo, first_strike);
    it().timer = static_cast<std::int16_t>(by_level(12, 10, 8, 7));
    strike(131);
    around_.play(swings);
}

// Each strike follows only when the one before has met him, the second one sometimes without
void Giran::do_combo() {
    if (it().step == third_strike && it().flags.has_struck) {
        if (++it().timer <= 8) return;
        it().more().stands_firm = false;
        return begin_to_jump(Jump::onto_him);
    }
    if (!ended()) return;
    if (it().step == first_strike && (it().flags.has_struck || chance(2) != 0)) {
        it().step = second_strike;
        strike(131);
        around_.play(306);
    } else if (it().step == second_strike && it().flags.has_struck) {
        it().step = third_strike;
        strike(132);
        std::int16_t& power = it().extra_power[ThingState::strike_box];
        power = static_cast<std::int16_t>(power + 4);
        fling_with(0x150, -0x5a0);
        around_.play(302);
        look_at_player();
    } else {
        end_attack();
    }
}

}  // namespace game
