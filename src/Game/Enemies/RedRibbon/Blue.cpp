#include "Game/Enemies/RedRibbon/Blue.hpp"

#include <cstdlib>

namespace game {
namespace {

constexpr int pictures = 139;
constexpr int jumps_up = 200;  // sounds
constexpr int runs_off = 202;
constexpr int comes_to_ground = 203;

}  // namespace

bool Blue::enter() {
    if (!come({.looks = "blue", .box = {-12, -10, 12, 16}, .first_hit_step = 34, .tiles = 56, .picture = {pictures, 0}})) return false;
    start(&Blue::come_in, stands_there);
    it().flags.repeats = it().flags.hidden = true;
    it().set_speed(0, 0);
    return true;
}

void Blue::come_in() {
    if (talk_is_over()) {
        it().flags.hidden = false;
        return begin_right_here({0x6c00, 0x14758});
    }
    if (it().timer == 0) {
        if (cue() == 0) return;
        it().flags.hidden = false;
        if (!follow(around_.data().path("blue-intro"))) return;
        it().flags.repeats = true;
        begin_next_path();
    } else if (cue() > 1) {
        recover();
    }
}

void Blue::choose() {
    struct Shares {
        int wait, walk, walk_back, dash, hop_back, jump, jump_to_dive, attack;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const Shares shares = distance < 0x1800   ? Shares{0, 0, 2, 0, 3, 1, 3, 7}
                          : distance < 0x3000 ? Shares{3, 1, 2, 0, 2, 1, 2, 5}
                          : distance < 0x6400 ? Shares{2, 2, 1, 3, 0, 0, 3, 5}
                                              : Shares{1, 2, 0, 6, 0, 0, 3, 4};
    switch (pick(number, {shares.wait, shares.walk, shares.walk_back, shares.dash, shares.hop_back, shares.jump, shares.jump_to_dive, shares.attack})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_walk(false);
        case 2: return begin_to_walk(true);
        case 3: return begin_to_dash();
        case 4: look_at_player(); return begin_to_hop_back();
        case 5: return begin_to_jump(Jump::away);
        case 6: return begin_to_jump(Jump::to_dive);
        case 7: return choose_attack();
        default: return;
    }
}

void Blue::choose_attack() {
    struct Shares {
        int punch, kick, blast, stare, stones, dash;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x3000 ? Shares{7, 7, 0, 1, 1, 0} : distance < 0x5800 ? Shares{1, 1, 4, 5, 5, 0} : Shares{0, 0, 4, 5, 7, 0};
    if (does(&Blue::stare)) {  // the player stands still now
        shares.dash = shares.stare + shares.punch + shares.kick + 1;
        shares.punch = shares.kick = shares.stare = 0;
        --shares.stones;
    }
    switch (pick(number, {shares.punch, shares.kick, shares.blast, shares.stare, shares.stones, shares.dash})) {
        case 0: maybe_strike_in_a_row(); return begin_to_punch();
        case 1: maybe_strike_in_a_row(); return begin_to_kick();
        case 2: return begin_to_blast();
        case 3: return begin_to_stare();
        case 4: return begin_with_stones();
        case 5: it().more().own_29 = true; return begin_to_dash();
        default: return;
    }
}

void Blue::choose_after_guard() {
    struct Shares {
        int punch, kick, blast, stones;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const Shares shares = distance < 0x3000 ? Shares{5, 6, 2, 3} : distance < 0x5800 ? Shares{1, 1, 4, 10} : Shares{0, 0, 6, 10};
    switch (pick(number, {shares.punch, shares.kick, shares.blast, shares.stones})) {
        case 0: return begin_to_punch();
        case 1: return begin_to_kick();
        case 2: return begin_to_blast();
        case 3: return begin_with_stones();
        default: return;
    }
}

void Blue::maybe_strike_in_a_row() {
    if (is_weakened() && chance(2) != 0) it().more().own_29 = true;
}

void Blue::start_still(void (Blue::*what)(), Step step) {
    start(what, step);
    look_at_player();
    it().set_speed(0, 0);
}

void Blue::begin_attack(void (Blue::*what)(), Step step) {
    start_still(what, step);
    it().more().stands_firm = true;
}

void Blue::end_attack() { it().more().stands_firm = false; }

// The colours of his eyes and hands
void Blue::look_strange(int colours) { around_.pictures().load_colours({pictures, static_cast<std::uint8_t>(colours)}, it().sprite.palette & 15); }

void Blue::begin_to_wait() {
    start_still(&Blue::wait, stands_there);
    it().flags.repeats = true;
    it().timer = in_16_bits(by_level(56, 56, 28, 28));
}

void Blue::wait() {
    stands() ? do_not_sink() : begin_to_fall();
    if (sees_opponent(-38, -40, 90, 88)) --it().timer;
    if (--it().timer < 0) choose();
}

void Blue::begin_to_walk(bool back) {
    start(&Blue::walk, walks);
    look_at_player();
    it().speed.y = 0;
    if (back) it().step = walks_back;
    go(back ? -0x100 : by_level(0x120, 0x120, 0x140, 0x140));
    it().timer = 1;
}

// True if he does
bool Blue::strikes_who_is_near() {
    if (chance(2) == 0 || !sees_opponent(0, -18, 40, 40)) return false;
    chance(2) != 0 ? begin_to_punch() : begin_to_kick();
    return true;
}

void Blue::walk() {
    stands() ? do_not_sink() : begin_to_fall();
    if (++it().count % 4 == 0 && strikes_who_is_near()) return;
    if (ended() && --it().timer <= 0) choose();
}

void Blue::begin_to_dash() {
    start(&Blue::dash, dashes);
    look_at_player();
    it().speed.y = 0;
    go(by_level(0x400, 0x500, 0x600, 0x600));
    it().flags.repeats = true;
    it().timer = in_16_bits(by_level(4, 3, 2, 2));
    around_.play(runs_off);
}

void Blue::dash() {
    if (it().step == slows_down) {
        slow_down(0x40);
        if (!ended()) return;
        it().speed.x = 0;
        return choose();
    }
    if (strikes_in_a_row()) {
        if (sees_opponent(0, -18, 16, 40)) return begin_to_punch();
        if (!it().contact.wall_ahead) return;
        it().more().own_29 = false;
        return begin_to_hop_back();
    }
    if (strikes_who_is_near() || !ended() || --it().timer != 0) return;
    it().step = slows_down;
    it().flags.repeats = false;
}

void Blue::begin_to_hop_back() {
    start(&Blue::hop_back, hops_back);
    it().speed.y = -0x200;
    go(by_level(-0x280, -0x300, -0x300, -0x300));
    it().flags.repeats = it().flags.falls = true;
    around_.play(runs_off);
}

void Blue::hop_back() {
    if (it().step == lands_from_hop) {
        if (ended()) choose();
    } else if (stands()) {
        it().set_speed(0, 0);
        it().step = lands_from_hop;
        it().flags.repeats = false;
    }
}

void Blue::begin_to_jump(Jump how) {
    start(&Blue::jump, crouches);
    look_at_player();
    it().timer = in_16_bits(static_cast<int>(how));
}

void Blue::begin_to_fall() {
    start(&Blue::jump, comes_down);
    it().flags.falls = true;
    it().speed.y = 0;
}

void Blue::jump() {
    if (it().step == crouches) {
        if (!ended()) return;
        it().set_speed(0, -0x480);
        it().flags.falls = it().flags.repeats = true;
        it().step = jumps;
        return around_.play(jumps_up);
    }
    if (it().step == has_landed) {
        if (!ended()) return;
        end_attack();
        return choose();
    }
    if (it().step == jumps && it().speed.y > -64) {
        it().step = turns_over;
        it().flags.repeats = it().flags.ended = false;
    }
    if (it().step == turns_over && ended()) {
        it().flags.repeats = true;
        it().step = comes_down;
    }
    const bool will_dive = it().timer == static_cast<int>(Jump::to_dive);
    will_dive ? steer(0x5000, 0x6000) : steer(0x8a00, 0x9800);
    if (will_dive && std::abs(it().speed.y) < 0x100) return begin_to_dive();
    if (!stands()) return;
    around_.play(comes_to_ground);
    it().speed.x = 0;
    it().flags.repeats = false;
    it().step = has_landed;
}

// So that the player is between `near` and `far` away
void Blue::steer(int near, int far) {
    constexpr int fastest = 0x200;
    const int distance = distance_x();
    if (distance < near)
        go_faster(-40, fastest);
    else if (distance < far)
        slow_down(0x40);
    else
        go_faster(40, fastest);
}

}  // namespace game
