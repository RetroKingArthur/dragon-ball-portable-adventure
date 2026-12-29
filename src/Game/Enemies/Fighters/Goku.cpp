#include "Game/Enemies/Fighters/Goku.hpp"

namespace game {

bool Goku::enter() {
    const engine::AnimationName picture = is_strong() ? engine::AnimationName{4, 27} : engine::AnimationName{34, 47};
    if (!come({.looks = "goku-enemy", .box = {-12, -10, 12, 10}, .first_hit_step = 61, .tiles = 30, .picture = picture})) return false;
    if (!is_strong()) {
        it().power = static_cast<std::int8_t>(it().power - 5);
        if (talk_is_over()) it().place = {0x7a00, 0x1ee00};
    }
    begin_to_wait();
    around_.make(std::make_unique<GokusPole>(around_, it(), is_strong()));
    return true;
}

// He does not hold his arms up, but strikes back at once or gets away
void Goku::guard() {
    const int number = chance(16);
    const bool is_near = distance_x() < 0x3a00;
    if (it().level == 0)
        forget_hits();
    else
        it().guard_memory >>= 2;
    it().more().own_28 = it().more().stands_firm = true;
    if (is_near) return hop_off();
    number < 6 ? begin_wave(WavePower::beam) : begin_to_run();
}

void Goku::choose() {
    struct Shares {
        int wait, walk, hop, run, hop_back, jump, jump_away, near;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const bool has_wall_behind = it().contact.wall_behind;
    // Not far away nothing comes out of it once in 16 times
    const Shares shares = distance < 0x2000   ? (has_wall_behind ? Shares{0, 0, 7, 0, 0, 1, 0, 8} : Shares{0, 0, 0, 0, 5, 1, 2, 8})
                          : distance < 0x5000 ? Shares{2, 1, 0, 0, 2, 2, 2, 6}
                          : distance < 0x7800 ? Shares{2, 4, 0, 4, 1, 2, 5, 5}
                                              : Shares{0, 2, 3, 4, 0, 3, 5, 4};
    switch (pick(number, {shares.wait, shares.walk, shares.hop, shares.run, shares.hop_back, shares.jump, shares.jump_away, shares.near})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_walk(walks, by_level(0x100, 0x110, 0x118, 0x120));
        case 2: return begin_to_hop(hops, chance(256) + 0x400);
        case 3: return begin_to_run();
        case 4: return begin_to_hop(hops_back, -0x190 - chance(256));
        case 5: return crouch(after_him);
        case 6: return crouch(away);
        case 7: return choose_near();
        default: return;
    }
}

void Goku::choose_near() {
    struct Shares {
        int wave, pole, combination, run, hop_off, jump;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2000 ? Shares{1, 2, 7, 0, 3, 3} : distance < 0x5000 ? Shares{1, 2, 6, 2, 2, 3} : Shares{5, 1, 3, 4, 0, 3};
    if (does(&Goku::hop)) {
        shares.combination += shares.hop_off;
        shares.hop_off = 0;
    }
    switch (pick(number, {shares.wave, shares.pole, shares.combination, shares.run, shares.hop_off, shares.jump})) {
        case 0: return begin_wave(WavePower::beam);
        case 1: return begin_with_pole();
        case 2: return begin_combination();
        case 3: return begin_to_run();
        case 4: return hop_off();
        case 5: return crouch(straight_up);
        default: return;
    }
}

void Goku::wait_nearby() {
    if (it().timer % 8 != 0 || chance(2) == 0 || !sees_opponent(-32, -48, 82, 88)) return;
    if (is_strong())
        it().timer = 1;
    else if (it().timer > 8)
        it().timer = 8;
}

void Goku::begin_to_run() {
    start(&Goku::run, runs);
    look_at_player();
    it().speed.y = 0;
    go(by_level(0x340, 0x380, 0x3c0, 0x400));
    it().timer = 3;
    it().flags.repeats = true;
    show_fury_once(colours_of_fury());
}

void Goku::run() {
    if (sees_opponent(-12, -60, 40, 80)) return choose_near();
    if (!ended() && !it().contact.wall_ahead) return;
    if (--it().timer <= 0) return end_attack();
    if (it().timer == 1) it().flags.repeats = false;
}

void Goku::begin_to_hop(int step, int speed) {
    start(&Goku::hop, step);
    look_at_player();
    leave_ground_by_hop(speed, 0x1a0);
}

void Goku::hop_off() {
    start(&Goku::hop, hops_back);
    look_at_player();
    leave_ground_by_hop(-0x1a0 - chance(256), 0x120);
    it().contact = {};
    it().count = 1;  // he attacks after it
    show_fury_once(colours_of_fury());
}

void Goku::end_hop() {
    it().more().stands_firm = false;
    if (it().count != 0) return choose_near();
    end_shown_fury();
    choose();
}

void Goku::crouch(Jump which) {
    begin_to_jump(which);
    it().path_step = static_cast<std::uint8_t>(chance(16));  // when he looks whether he can kick
}

void Goku::leave_ground() {
    it().set_speed(0, chance(4) != 0 ? -0x480 : -0x320);
    const int fastest = by_level(0x1a0, 0x1d0, 0x1f0, 0x200);
    if (it().path_time == after_him) jump_towards(fastest);
    if (it().path_time == away) go(-fastest);
}

bool Goku::act_in_air() {
    if (it().path_time == straight_up) {
        steer_to_opponent(0x4800, 0x5800);
        if (it().speed.y <= -0x100) return true;
        begin_far_kick();
        return false;
    }
    if (it().path_time == after_him) steer_to_opponent(0x1800, 0x3000);
    if (++it().path_step % 16 != 0 || !sees_opponent(-12, -40, 48, 68)) return true;
    begin_to_kick();
    return false;
}

void Goku::begin_to_kick() {
    begin_attack(&Goku::kick, kicks_down);
    it().set_speed(0, 0);
    strike_with(133, swings);
    show_fury_once(colours_of_fury());
}

void Goku::kick() {
    if (stands()) return end_kick_on_ground();
    if (ended()) end_kick_in_air();
}

void Goku::begin_far_kick() {
    begin_attack(&Goku::kick_far, draws_back);
    it().set_speed(-0x1d0, -0x180);  // to the left in any case
    strike_with(136, swings);
    show_fury_once(colours_of_fury());
}

void Goku::kick_far() {
    if (stands()) return end_kick_on_ground();
    if (it().step == draws_back) {
        slow_down(32);
        if (!ended()) return;
        it().flags.repeats = true;
        it().step = flies_with_kick;
        around_.play(swings_again);
        it().set_speed(it().ahead(0x3a0), 0x300);
    } else if (it().step == flies_with_kick) {
        if (it().count == 0 && it().flags.has_struck) {
            it().count = 1;
            if (chance(2) != 0) return begin_to_kick();
        }
        if (++it().timer <= 36 && !it().contact.wall_ahead) return;
        it().flags.repeats = false;
        it().step = ends_kick;
    } else if (ended()) {
        end_kick_in_air();
    }
}

void Goku::begin_combination() {
    begin_attack(&Goku::strike_on, gets_ready);
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(12, 10, 8, 7));
    show_fury_once(colours_of_fury());
}

void Goku::strike_on() {
    if (!ended()) return;
    const bool has_met_him = it().flags.has_struck;
    const auto next = [this](int step, int number, int sound) {
        it().step = static_cast<std::uint8_t>(step);
        strike_with(number, sound);
    };
    switch (it().step) {
        case gets_ready:
            if (--it().timer == 0) next(first_strike, 131, swings);
            return;
        case first_strike:
            if (!has_met_him && chance(2) == 0) return end_attack();
            return next(second_strike, 131, swings_again);
        case second_strike:
            if (!has_met_him) return end_attack();
            next(third_strike, 132, swings_hard);
            return look_at_player();
        case third_strike:
            if (!is_strong() || !has_met_him) return end_attack();
            if (chance(4) == 0) return send_at_once(WavePower::longer);
            next(last_strike, 133, 306);
            return look_at_player();
        default:
            if (!has_met_him || it().level == 0) return end_attack();
            send_at_once(WavePower::longer);
    }
}

void Goku::begin_with_pole() {
    begin_attack(&Goku::whirl_pole, crouches);
    it().set_speed(0, 0);
    it().timer = 32;
    show_fury_once(colours_of_fury());
}

void Goku::whirl_pole() {
    constexpr int whirrs = 307;
    switch (it().step) {
        case crouches:
            if (ended() && --it().timer == 0) it().step = takes_pole;
            return;
        case takes_pole:
            if (!ended()) return;
            it().step = whirls_pole;
            strike_with(134, swings);
            it().timer = 0;
            it().flags.repeats = true;
            return;
        case whirls_pole:
            if (it().timer % 16 == 0) {
                around_.shake(1);
                around_.play(whirrs);
                it().flags.has_struck = false;
            }
            if (++it().timer <= 32) return;
            it().flags.repeats = false;
            around_.flash();
            around_.shake(4);
            it().step = strikes_with_pole;
            strike(135);
            it().timer = 0;
            return;
        default:
            if (it().age == 0x80) around_.play(whirrs);
            if (!ended() || ++it().timer <= 9) return;
            end_shown_fury();
            it().more().stands_firm = false;
            begin_to_wait();
    }
}

void Goku::begin_wave(WavePower power) {
    if (!is_strong())
        power = WavePower::short_one;
    else if (power == WavePower::beam && chance(2) != 0)
        power = WavePower::wide_beam;
    begin_to_send(power, by_level(64, 56, 52, 48) + (power == WavePower::wide_beam ? 20 : 0));
    it().path_step = static_cast<std::uint8_t>(power);
    show_fury_once(colours_of_fury());
}

// After his strikes he does not have to gather it
void Goku::send_at_once(WavePower power) {
    begin_wave(power);
    it().timer = 2;
    it().step = holds;
    it().flags.repeats = false;
    around_.make(std::make_unique<TurtleWaveLight>(around_, it(), power_));
}

bool GokusPole::enter() {
    constexpr int pictures = 4;
    begin_as_look();
    ThingState::Flags& flags = me().flags;
    flags.is_still = flags.stays_when_far = flags.shares_tiles = flags.goes_with_owner = flags.no_hits = true;
    return give_picture(45, {pictures, static_cast<std::uint8_t>(of_strong_one_ ? 28 : 16)});
}

void GokusPole::behave() {
    const ThingState* const goku = owner();
    if (goku == nullptr) return me().vanish();
    const engine::AnimationName pole = around_.data().looks("goku-enemy-pole").at(static_cast<const PlacedState*>(goku)->step);
    me().sprite.show(pole);
    me().flags.hidden = pole.number == 0 && pole.variant == 0;
    if (me().flags.hidden) me().sprite.begin_again();
}

}  // namespace game
