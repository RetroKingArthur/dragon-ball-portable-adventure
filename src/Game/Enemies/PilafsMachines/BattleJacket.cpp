#include "Game/Enemies/PilafsMachines/BattleJacket.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/PilafsMachines/BattleJacketWeapons.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"

#include <cstdlib>

namespace game {
namespace {

constexpr engine::AnimationName large_flash{72, 2};
constexpr int takes_off = 402;  // sounds
constexpr int comes_down_on_feet = 403;
constexpr int lifts_off = 408;
constexpr int swings = 502;
constexpr int explodes = 504;
constexpr int bursts = 505;
constexpr int lands = 609;

}  // namespace

bool BattleJacket::enter() {
    if (!come({.looks = "battle-jacket", .box = {-12, -10, 12, feet}, .first_hit_step = first_hit, .tiles = 154, .picture = {147, 0}})) return false;
    PlacedFlags& more = it().more();
    more.keeps_being_hit = more.is_heavy = more.is_machine = more.ends_in_own_way = true;
    begin_to_wait();
    return true;
}

void BattleJacket::guard() {
    it().more().own_28 = true;
    if (forgets_hits()) forget_hits();
    choose_attack();
}

void BattleJacket::choose_attack() {
    struct Shares {
        int punch, shoot, missiles, jump;
    };
    const int number = chance(16);
    const int distance = distance_x();
    if (is_weakened()) ++it().own_time;
    const bool is_cornered = distance < 0x3000 && it().contact.wall_behind;
    const Shares shares = is_cornered ? Shares{3, 2, 1, 10} : distance < 0x3000 ? Shares{13, 2, 1, 0} : distance < 0x6000 ? Shares{2, 7, 6, 1} : Shares{0, 8, 6, 2};
    switch (pick(number, {shares.punch, shares.shoot, shares.missiles, shares.jump})) {
        case 0: return begin_to_punch();
        case 1: return begin_to_shoot();
        case 2: return begin_missiles();
        case 3: return is_furious() ? begin_to_fly_up() : begin_to_jump(is_cornered ? over_him : near);
        default: return;
    }
}

// The longer it did not fly up, the more it wants to
void BattleJacket::choose() {
    struct Shares {
        int fly, walk, walk_back, walk_far, jump, attack;
    };
    constexpr int long_ago = 12;
    const int number = chance(16);
    const int distance = distance_x();
    it().own_time = in_16_bits(it().own_time + (is_weakened() ? 2 : 1));
    Shares shares = distance < 0x2000   ? (it().contact.wall_behind ? Shares{1, 1, 0, 5, 1, 8} : Shares{1, 1, 4, 1, 1, 8})
                    : distance < 0x5000 ? Shares{1, 1, 1, 0, 2, 8}
                    : distance < 0x7800 ? Shares{1, 4, 1, 0, 2, 8}
                                        : Shares{1, 4, 0, 3, 3, 6};
    if (it().own_time > long_ago) shares.fly = 6;
    switch (pick(number, {shares.fly, shares.walk, shares.walk_back, shares.walk_far, shares.jump, shares.attack})) {
        case 0: it().own_time = 0; return begin_to_fly_up();
        case 1: return begin_to_walk(1);
        case 2: return begin_to_walk(-1);
        case 3: begin_to_walk(4); it().more().stands_firm = true; return;
        case 4: return begin_to_jump(away);
        case 5: return choose_attack();
        default: return;
    }
}

void BattleJacket::begin_attack(void (BattleJacket::*what)(), Step step) {
    start(what, step);
    look_at_player();
    it().set_speed(0, 0);
    it().more().stands_firm = true;
}

void BattleJacket::end_attack() {
    it().more().stands_firm = false;
    begin_to_wait();
}

void BattleJacket::begin_to_wait() {
    if (it().health <= 0) return begin_breaking();
    stand_ready();
    start(&BattleJacket::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
}

void BattleJacket::wait() {
    if (!stands()) return begin_to_fall();
    if (--it().timer != 0) return;
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    choose();
}

void BattleJacket::begin_to_walk(int times) {
    start(&BattleJacket::walk, walks);
    look_at_player();
    it().set_speed(0, -0x100);
    it().flags.repeats = true;
    it().count = in_16_bits(times);
    it().timer = in_16_bits(std::abs(times) * 16);
    around_.play(lifts_off);
}

void BattleJacket::walk() {
    do_not_sink();
    if (it().timer < 0) {
        slow_down(16);
        if (it().speed.x == 0) {
            it().more().stands_firm = false;
            it().speed.y = 0;
            return choose();
        }
    } else {
        --it().timer;
        const bool goes_ahead = it().count >= 0;
        if (goes_ahead && it().contact.wall_ahead) {
            it().count = -1;
            it().speed.x = 0;
        }
        go_faster(goes_ahead ? 16 : -16, 0x300);
    }
    if (it().timer % 8 == 0 && !it().more().stands_firm && chance(2) != 0 && sees_opponent(0, -40, 40, 82)) return begin_to_punch();
    stir_ground_below(it().timer);
}

void BattleJacket::begin_to_punch() {
    begin_attack(&BattleJacket::punch, draws_back);
    it().timer = in_16_bits(by_level(20, 16, 10, 10));
    it().path_step = static_cast<std::uint8_t>(by_level(64, 20, 20, 16));
    strike(111);
    if (!is_furious())
        it().timer = in_16_bits(it().timer + 8);
    else if (!around_.level().mode.is_easier)
        it().timer = it().level != 0 ? 2 : 6;
    show_anger();
    around_.play(lifts_off);
}

void BattleJacket::punch() {
    do_not_sink();
    switch (it().step) {
        case draws_back:
            if (!ended() || --it().timer != 0) break;
            it().step = punches;
            around_.play(swings);
            break;
        case punches:
            if (!ended()) break;
            it().speed.x = 0;
            calm_down_again();
            if (--it().path_step == 0) it().step = has_punched;
            break;
        default:
            if (ended()) return end_attack();
    }
    const int distance = distance_x();
    if (distance < 0x2400)
        go_faster(-64, 0x320);
    else if (distance < 0x3000)
        slow_down(128);
    else
        go_faster(6, 0x320);
    stir_ground_below(++it().path_time);
}

void BattleJacket::begin_to_shoot() {
    begin_attack(&BattleJacket::shoot, lifts_gun);
    it().timer = in_16_bits(by_level(20, 12, 10, 8));
    it().path_step = static_cast<std::uint8_t>(by_level(24, 22, 20, 16));
    it().count = in_16_bits(by_level(24, 28, 32, 32));
    if (is_strong() && chance(2) != 0) it().count = in_16_bits(it().count * 2);
    show_anger();
}

void BattleJacket::send_bullet() {
    constexpr int straight_up = engine::full_turn * 3 / 4;
    constexpr int highest = engine::full_turn - 32;
    constexpr int lowest = 224;
    int angle = 0;
    if (it().level != 0) {
        const int x = it().ahead((opponent().place.x - it().place.x) >> 8);
        const int y = (opponent().place.y - it().place.y) >> 8;
        angle = engine::direction(in_16_bits(x), in_16_bits(y)) >> 6;
        if (angle >= straight_up && angle <= highest)
            angle = highest;
        else if (angle >= lowest && angle < highest)
            angle = lowest;
        angle = (angle + 19 - chance(32)) & (engine::full_turn - 1);
    } else {
        angle = chance(32) + 15;
    }
    const int speed = chance(256) | 0x600;
    const auto at = static_cast<std::size_t>(angle);
    const int across = engine::sine_wave()[at + engine::full_turn / 4];
    const int down = engine::sine_wave()[at];
    around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {4, -24}, .speed = {speed * across >> 14, speed * down >> 14}, .acceleration = {across >> 8, down >> 8}, .strike = 113}));
}

void BattleJacket::shoot() {
    do_not_sink();
    switch (it().step) {
        case lifts_gun:
            if (!ended() || --it().timer != 0) return;
            it().step = fires;
            it().flags.repeats = true;
            return;
        case fires:
            if (it().level != 0) look_at_player();
            if (it().age == 64) send_bullet();
            if (--it().count != 0) return;
            it().step = lowers_gun;
            it().flags.repeats = false;
            return calm_down_again();
        default:
            if (--it().path_step == 0) end_attack();
    }
}

void BattleJacket::begin_missiles() {
    begin_attack(&BattleJacket::use_missiles, opens);
    it().timer = in_16_bits(by_level(10, 8, 10, 10));
    it().path_step = static_cast<std::uint8_t>(by_level(30, 20, 20, 16));
    show_anger();
    const bool sends_many = is_weakened() || (it().level != 0 && chance(2) != 0);
    it().path_time = sends_many ? 5 : 3;
}

void BattleJacket::send_missiles() {
    const bool is_near = distance_x() < 0x5800;
    for (int i = 0; i < it().path_time; ++i) {
        const int y = chance(8) - 48;
        const int speed = by_level(96, 128, 128, 160) + chance(is_near ? 128 : 256);
        const int more = by_level(6, 6, 8, 10) + chance(is_near ? 4 : 16);
        around_.make(std::make_unique<Missile>(around_, it(), Missile::Plan{.from = {i * 4 - 16, y}, .speed = speed, .acceleration = more, .waits = 4, .turn = is_near ? 36 : 32, .steps = is_near ? 92 : 80, .strike = 112}));
    }
}

void BattleJacket::use_missiles() {
    do_not_sink();
    if (!ended()) return;
    switch (it().step) {
        case opens:
            if (--it().timer != 0) return;
            send_missiles();
            it().step = Step::sends_missiles;
            it().flags.repeats = true;
            it().timer = (it().level != 0 && chance(2) != 0) || chance(4) == 0 ? 3 : 1;  // with 3 it sends more of them
            return;
        case Step::sends_missiles:
            if (it().timer <= 0) {
                calm_down_again();
                if (--it().path_step == 0) it().step = closes;
                return;
            }
            if (it().timer == 2) send_missiles();
            if (it().timer == 1) it().flags.repeats = false;
            --it().timer;
            return;
        default: end_attack();
    }
}

void BattleJacket::begin_to_jump(JumpKind kind) {
    start(&BattleJacket::jump, crouches);
    it().speed.x = 0;
    set_weight(8, 0x300);
    it().timer = in_16_bits(kind);
    it().more().stands_firm = true;
}

void BattleJacket::begin_to_fall() {
    start(&BattleJacket::jump, falls);
    it().set_speed(0, 0);
    stand_ready();
    it().flags.falls = it().flags.repeats = it().more().stands_firm = true;
}

void BattleJacket::steer_in_air() {
    const auto keep_distance = [this](int distance, int least, int most) {
        if (distance < least)
            go_faster(-12, 0x280);
        else if (distance < most)
            slow_down(16);
        else
            go_faster(12, 0x280);
    };
    switch (it().timer) {
        case near: look_at_player(); return keep_distance(distance_x(), 0x1800, 0x3000);
        case away: return keep_distance(distance_x(), 0x7800, 0x9400);
        case over_him: {  // until it is so far behind him
            const int behind = it().ahead(it().place.x - opponent().place.x);
            return behind < 0x7800 ? go_faster(12, 0x280) : behind < 0x9400 ? slow_down(16) : go_faster(-12, 0x280);
        }
        default: return;
    }
}

void BattleJacket::land(int sound) {
    it().set_speed(0, 0);
    it().step = has_landed;
    it().flags.repeats = false;
    around_.play(sound);
    around_.shake(6);
    dust_on_both_sides({-24, feet});
}

void BattleJacket::jump() {
    switch (it().step) {
        case crouches:
            if (!ended()) return;
            it().step = rises;
            it().flags.repeats = it().flags.falls = true;
            it().speed.y = -0x1a0;
            around_.play(takes_off);
            return;
        case has_landed:
            if (!ended()) return;
            it().more().stands_firm = false;
            return it().timer != 0 ? choose_attack() : begin_to_wait();
        case rises:
            if (it().speed.y > -64) {
                it().step = falls;
                it().gravity = 50;
            }
            break;
        default: break;
    }
    steer_in_air();
    if (!stands()) return;
    land(lands);
    around_.play(comes_down_on_feet);
}

void BattleJacket::begin_breaking() {
    start(&BattleJacket::break_apart, breaks);
    it().set_speed(0, 0);
    stand_ready();
    ThingState::Flags& flags = it().flags;
    flags.no_hits = true;
    flags.goes_through = flags.is_still = flags.repeats = false;
    if (!stands()) flags.falls = true;
    take_own_colours();
    stop_flicker(around_, it());
}

Body::Pair BattleJacket::place_near() {
    const auto beside = [this](int place) { return place + 0x7ff - chance(0x2000); };
    const int x = beside(it().place.x);
    return {x, beside(it().place.y)};
}

void BattleJacket::break_apart() {
    if (stands()) {
        it().flags.is_still = true;
        it().speed.y = 0;
    }
    if (it().timer % 4 == 0) {
        flash_at(around_, &it(), place_near(), {72, 1});
        around_.play(explodes);
        if (it().timer % 8 == 0) {
            throw_pieces(1);
            it().shake_time = 8;
        }
    }
    if (it().step != is_broken && it().timer == 48) {
        around_.shake(7);
        around_.flash();
        flash(around_, &it(), large_flash);
        for (int i = 0; i < 3; ++i) flash_at(around_, &it(), place_near(), large_flash);
        around_.play(bursts);
        throw_pieces(3);
        count_beaten(it(), place(), around_);
        it().step = is_broken;
    }
    ++it().timer;
}

// In the air, far behind everything
void BattleJacket::begin_to_explode() {
    start(&BattleJacket::explode, is_hit_from_above);
    it().speed = {36, 64};
    ThingState::Flags& flags = it().flags;
    flags.repeats = flags.no_hits = flags.never_falls = true;
    flags.falls = false;
    take_own_colours();
    stop_flicker(around_, it());
    it().sprite.flags.priority = 3;
}

void BattleJacket::explode() {
    if (it().timer % 8 == 0) {
        const auto beside = [this](int place) { return place + 0x1000 - chance(0x2000); };
        const int x = beside(it().place.x);
        if (ThingState* const smoke = flash_at(around_, &it(), {x, beside(it().place.y)}, {69, 2}); smoke != nullptr) {
            smoke->sprite.flags.priority = 3;
            smoke->acceleration.y = -8;
        }
        around_.play(explodes);
        it().shake_time = 8;
    }
    if (it().timer == 48) {
        around_.shake(7);
        around_.flash();
        flash(around_, &it(), large_flash);
        around_.play(bursts);
        count_beaten(it(), place(), around_);
        it().more().unknown_14 = true;
        it().timer = 50;
    }
    ++it().timer;
}

}  // namespace game
