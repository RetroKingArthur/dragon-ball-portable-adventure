#include "Game/Enemies/Fighters/Yamcha.hpp"

#include "Game/Enemies/Grip.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
constexpr int jumps_up = 200;  // sounds
constexpr int hops_up = 202;
constexpr int comes_to_ground = 203;
constexpr int swings = 301;
constexpr int swings_wide = 502;
}  // namespace

bool Yamcha::enter() {
    const engine::AnimationName picture{123, static_cast<std::uint8_t>(is_again() ? 41 : 0)};
    if (!come({.looks = "yamcha", .box = {-12, -16, 12, 18}, .first_hit_step = 24, .tiles = 64, .picture = picture})) return false;
    if (is_again()) {
        it().power = static_cast<std::int8_t>(it().power + 5);
        it().defence = static_cast<std::int8_t>(it().defence + 4);
        begin_to_wait();
    } else {
        start(&Yamcha::come_in, talks);
        it().flags.repeats = true;
        it().set_speed(0, 0);
    }
    around_.make(std::make_unique<Grip>(around_, it(), Grip::Plan{.looks = "yamcha-grab-box", .reaches = runs, .last = throws, .times = around_.data().numbers("yamcha-holds")}));
    PlacedState* const friend_of_his = around_.place({.kind = static_cast<int>(PlacedKind::puar), .variant = place().colour, .level = it().level, .x = place().x, .y = place().y});
    if (friend_of_his != nullptr) {
        friend_of_his->owner = around_.name_of(it());
        friend_of_his->flags.looks_left |= it().flags.looks_left;
    }
    return true;
}

void Yamcha::come_in() {
    if (talk_is_over()) {
        look_at_player();
        return begin_right_here({0x16400, 0x14500});
    }
    if (it().timer != 0 || cue() == 0 || !follow(around_.data().path("yamcha-intro"))) return;
    it().flags.repeats = true;
    recover();
}

void Yamcha::choose() {
    struct Shares {
        int hop_back, hop, strike, dash, send, jump_back, long_hop, walk, walk_back;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x1800   ? Shares{4, 0, 4, 2, 0, 2, 2, 0, 2}
                    : distance < 0x3c00 ? Shares{2, 0, 5, 4, 0, 1, 1, 2, 2}
                    : distance < 0x6000 ? Shares{0, 3, 0, 6, 4, 0, 0, 1, 0}
                                        : Shares{0, 6, 0, 3, 2, 0, 2, 1, 0};
    if (is_at_limit(35)) shares.dash = 0;
    switch (pick(number, {shares.hop_back, shares.hop, shares.strike, shares.dash, shares.send, shares.jump_back, shares.long_hop, shares.long_hop, shares.walk, shares.walk_back})) {
        case 0: return begin_to_hop_back();
        case 1: return begin_to_hop(1);
        case 2: return begin_to_strike();
        case 3: return begin_to_dash();
        case 4: return begin_to_send();
        case 5: return begin_to_jump_back();
        case 6: return begin_to_hop(2);
        case 7: return begin_to_jump_to();
        case 8: return begin_to_walk(1);
        case 9: return begin_to_walk(-1);
        default: return;
    }
}

void Yamcha::begin_attack(void (Yamcha::*what)(), Step step) {
    start(what, step);
    look_at_player();
    it().more().stands_firm = true;
}

void Yamcha::begin_to_wait() {
    start(&Yamcha::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(36, 36, 18, 18));
    if (!stands()) return begin_to_fall();
    if (it().level < 2 ? chance(4) == 0 : chance(2) != 0) choose();
}

void Yamcha::wait() {
    if (!stands()) return begin_to_fall();
    if (it().timer % 4 == 0 && (chance(4) != 0 || it().level != 0 || is_again()) && sees_opponent(-28, -40, 64, 88)) it().timer = 1;
    if (--it().timer != 0) return;
    look_at_player();
    it().timer = static_cast<std::int16_t>(by_level(36, 36, 18, 18));
    choose();
}

void Yamcha::begin_to_walk(int times) {
    start(&Yamcha::walk, times < 0 ? walks_back : walks);
    look_at_player();
    it().speed.y = 0;
    go(times < 0 ? -0x100 : by_level(0x120, 0x120, 0x140, 0x140));
    it().timer = static_cast<std::int16_t>(std::abs(times));
    if (it().timer > 1) it().flags.repeats = true;
}

void Yamcha::walk() {
    if (!ended()) return;
    if (--it().timer <= 0) return begin_to_wait();
    if (it().timer == 1) it().flags.repeats = false;
}

void Yamcha::leave_ground(void (Yamcha::*what)(), Step step) {
    start(what, step);
    it().flags.falls = true;
}

void Yamcha::begin_to_hop(int times_faster) {
    leave_ground(&Yamcha::hop, hops);
    it().flags.repeats = true;
    go((chance(128) + 0x280) * times_faster);
    it().speed.y = static_cast<std::int16_t>(chance(64) - 0x1c0);
    dust(around_, it(), {});
    around_.play(hops_up);
}

void Yamcha::begin_to_hop_back() {
    leave_ground(&Yamcha::hop, hops_back);
    it().flags.repeats = true;
    it().flags.looks_left = !it().flags.looks_left;
    dust(around_, it(), {});
    it().flags.looks_left = !it().flags.looks_left;
    go(chance(64) - 0x2a0);
    it().speed.y = -0x1c0;
    around_.play(hops_up);
}

void Yamcha::turn_and_hop_back() {
    look_at_player();
    begin_to_hop_back();
}

void Yamcha::hop() {
    if (it().step == hops || it().step == hops_back) {
        if (!stands()) return;
        it().set_speed(0, 0);
        ++it().step;
        it().flags.repeats = false;
    } else if (++it().timer > 2) {
        begin_to_wait();
    }
}

void Yamcha::begin_to_jump_back() {
    leave_ground(&Yamcha::jump, crouches);
    it().flags.repeats = true;
    go(-0x40 - chance(64));
    it().speed.y = -0x2f0;
    dust(around_, it(), {});
    around_.play(jumps_up);
}

void Yamcha::begin_to_jump_to() {
    constexpr int fastest = 0x240;
    leave_ground(&Yamcha::jump, crouches);
    it().set_speed(std::clamp((opponent().place.x - it().place.x) >> 5, -fastest, fastest), -0x2f0);
    dust(around_, it(), {});
    around_.play(jumps_up);
}

void Yamcha::begin_to_fall() {
    leave_ground(&Yamcha::jump, comes_down);
    it().flags.repeats = true;
    it().speed.y = 0;
}

void Yamcha::jump() {
    if (it().step == crouches) {
        if (++it().timer <= 1) return;
        it().timer = 0;
        it().step = jumps;
        return;
    }
    if (it().step == has_landed) {
        if (++it().timer > 1) begin_to_wait();
        return;
    }
    if (it().step == jumps && it().speed.y > -64) {
        it().step = turns_over;
        it().flags.repeats = it().flags.ended = false;
    }
    if (it().step == turns_over && ended()) {
        it().step = comes_down;
        it().flags.repeats = true;
    }
    constexpr int same_height = 0x800;
    if (it().speed.y > -0x80 && std::abs(it().place.y - opponent().place.y) < same_height) return begin_to_follow_up();
    land();
}

void Yamcha::land() {
    if (!stands()) return;
    around_.play(comes_to_ground);
    it().speed.y = 0;
    it().step = has_landed;
}

void Yamcha::begin_to_strike() {
    start(&Yamcha::strike_twice, strikes);
    look_at_player();
    strike(39);
    it().more().stands_firm = true;
    it().timer = static_cast<std::int16_t>(by_level(4, 2, 2, 2));
    if (is_furious() || is_weakened()) it().timer >>= 1;
    show_fury_once(is_again() ? "yamcha-2" : "yamcha-1");
    around_.play(swings);
    if (!is_weakened() && it().level == 0 && chance(4) != 0) it().path_step = 1;  // only once
}

void Yamcha::strike_twice() {
    const auto has_met_him = [this] { return it().age > 0xdf && it().flags.has_struck; };
    if (has_met_him() && it().path_step == 0) {
        it().path_step = 1;
        around_.play(swings);
        it().sprite.begin_again();
        strike(39);
        it().flags.ended = false;
    }
    if ((it().level != 0 || is_again()) && has_met_him() && it().path_step != 0) return begin_to_follow_up();
    if (!ended()) return;
    it().more().stands_firm = false;
    end_shown_fury();
    if (--it().timer == 0) begin_to_wait();
}

void Yamcha::begin_to_dash() {
    begin_attack(&Yamcha::dash, gets_ready);
    it().timer = static_cast<std::int16_t>(by_level(24, 12, 8, 8));
    if (it().level != 0 && (is_furious() || is_weakened())) it().timer >>= 1;
    show_fury_once(is_again() ? "yamcha-2" : "yamcha-1");
}

void Yamcha::dash() {
    if (it().level != 0) look_at_player();
    if (it().step == gets_ready) {
        if (!ended() || --it().timer != 0) return;
        it().step = dashes;
        go(by_level(0x4a0, 0x500, 0x580, 0x580));
        it().speed.x >>= 1;
    } else if (++it().timer > 2) {
        begin_to_run();
    }
}

void Yamcha::begin_to_run() {
    start(&Yamcha::run, runs);
    it().more().stands_firm = it().flags.repeats = true;
    go(by_level(0x4a0, 0x500, 0x580, 0x580) + (is_weakened() ? 0xa0 : 0));
    it().timer = static_cast<std::int16_t>(by_level(36, 32, 30, 30));
    dust(around_, it(), {});
    around_.play(408);
}

void Yamcha::run() {
    const auto strike_now = [this] {
        begin_to_follow_up();
        it().speed.x = 0;
    };
    if (it().more().has_caught) {
        if (is_at_limit(47)) return strike_now();
        end_shown_fury();
        begin_to_catch();
    } else if (it().contact.wall_ahead) {
        it().more().stands_firm = false;
        end_shown_fury();
        begin_to_hop_back();
    } else if (--it().timer == 0) {
        strike_now();
    }
}

void Yamcha::begin_to_catch() {
    start(&Yamcha::hold_and_throw, catches);
    it().more().stands_firm = it().flags.repeats = it().more().catches = true;
    it().speed.x = 0;
    it().timer = 4;
    strike(40);
}

void Yamcha::hold_and_throw() {
    if (!ended()) return;
    if (it().step == catches) {
        if (--it().timer != 0) return;
        it().flags.repeats = false;
        it().step = throws;
        return strike(41);
    }
    it().more().stands_firm = it().more().catches = false;
    chance(4) != 0 ? turn_and_hop_back() : begin_to_wait();
}

void Yamcha::begin_to_follow_up() {
    start(&Yamcha::follow_up, follows_up);
    it().more().stands_firm = true;
    it().timer = 4;
    strike(42);
    around_.play(swings_wide);
}

void Yamcha::follow_up() {
    if (stands()) it().set_speed(0, 0);
    if (!ended()) return;
    it().more().stands_firm = false;
    end_shown_fury();
    if (!stands()) return begin_to_fall();
    chance(4) != 0 ? turn_and_hop_back() : begin_to_wait();
}

void Yamcha::begin_to_send() {
    begin_attack(&Yamcha::send, gathers);
    it().timer = static_cast<std::int16_t>(by_level(16, 12, 8, 8));
}

void Yamcha::send() {
    if (it().step == sends) {
        if (ended()) begin_to_wait();
        return;
    }
    if (it().age == 0x60) around_.make(std::make_unique<WaveLight>(around_, it(), is_again()));
    if (!ended() || --it().timer != 0) return;
    it().step = sends;
    around_.make(std::make_unique<YamchaWave>(around_, it(), Body::Pair{14, -12}));
    it().more().stands_firm = false;
}

namespace {
// Of the picture of somebody who sends a wave
constexpr int gathers_it = 20;
constexpr int lets_it_go = 21;
constexpr engine::AnimationName light{123, 31};
constexpr engine::AnimationName light_goes_out{123, 32};
constexpr engine::AnimationName wave{123, 33};
}  // namespace

bool WaveLight::enter() {
    begin_as_shot();
    if (maker()->kind == ThingState::Kind::player) {
        me().sprite.set_up(ThingSprite::first_tile + 0x800, 11, light, 2, {.priority = 2});
    } else {
        constexpr engine::AnimationName stronger_one{123, 42};
        const bool has_room = give_picture(24, of_stronger_one_ ? stronger_one : light);
        me().sprite.show(light);
        me().sprite.set_order(17);
        if (!has_room) return false;
    }
    me().flags.goes_through = me().flags.no_hits = me().flags.is_still = me().flags.never_falls = me().flags.stays_when_far = true;
    return true;
}

void WaveLight::behave() {
    const ThingState* const who = owner();
    if (who == nullptr || (who->sprite.variant != gathers_it && who->sprite.variant != lets_it_go)) return me().vanish();
    if (who->sprite.variant == lets_it_go) me().sprite.variant = light_goes_out.variant;
    me().flags.looks_left = who->flags.looks_left;
    me().place = who->place;
}

bool YamchaWave::enter() {
    constexpr int number = 43;
    begin_as_shot();
    if (is_from_player()) {
        me().sprite.set_up(ThingSprite::first_tile + 0xaa0, 11, wave, 2, {.priority = 2});
        strike(number, ThingState::strike_box, Power::own);
        me().timer = 1;  // goes on after a hit
    } else {
        give_picture(123, wave);
        strike(number);
    }
    put_before(from_);
    around_.play(401);
    me().flags.falls = me().flags.stays_when_far = me().flags.repeats = true;
    me().set_speed(me().ahead(0x460), -0x1a0);
    return true;
}

void YamchaWave::hit_by(ThingState& other) {
    me().flags.has_struck = false;
    me().flags.no_hits = true;
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) {
        if (me().timer == 0) me().contact = {.ground = true};
        return;
    }
    me().owner = around_.name_of(other);
    me().flags.looks_left = !me().flags.looks_left;
    turn_against_others();
    me().set_speed(-me().speed.x, -me().speed.y);
    around_.play(212);
    std::int16_t& power = me().extra_power[ThingState::strike_box];
    power = static_cast<std::int16_t>(power + (power >> 1));
}

void YamchaWave::behave() {
    me().flags.no_hits = false;
    if ((me().flags.has_struck && me().timer == 0) || me().contact.any()) burst();
}

}  // namespace game
