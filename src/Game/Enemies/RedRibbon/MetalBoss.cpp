#include "Game/Enemies/RedRibbon/MetalBoss.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Enemies/RedRibbon/MetalShell.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
}

bool MetalBoss::enter() {
    if (!come({.looks = "metal-boss", .box = {-20, -2, 20, 43}, .first_hit_step = 9, .tiles = 77, .picture = {125, 0}})) return false;
    PlacedFlags& more = it().more();
    more.is_heavy = more.keeps_being_hit = more.is_machine = more.ends_in_own_way = true;
    around_.make(std::make_unique<MetalShell>(around_, it(), MetalShell::Kind::whole));
    begin_to_wait();
    return true;
}

void MetalBoss::guard() {
    if (forgets_hits()) forget_hits();
    it().more().stands_firm = true;
    choose_attack();
}

void MetalBoss::choose() {
    struct Shares {
        int back, walk, run, strike, shoot;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const Shares shares = distance < 0x1800   ? Shares{8, 0, 0, 8, 0}
                          : distance < 0x5000 ? Shares{4, 0, 2, 10, 0}
                          : distance < 0x8c00 ? Shares{0, 4, 4, 2, 5}
                                              : Shares{0, 5, 6, 0, 5};
    const int many = it().level == 0 ? 0 : is_weakened() ? 2 : 1;
    switch (pick(number, {many, shares.back, shares.walk, shares.run, shares.strike, shares.shoot})) {
        case 0:
            it().more().own_29 = true;
            it().own_time = 8;  // attacks, one after the other
            return choose_attack();
        case 1: return begin_to_walk(chance(64) - 128, walks_back);
        case 2: return begin_to_walk(chance(64) + 128, walks);
        case 3: return begin_to_run();
        case 4: return begin_to_strike();
        case 5: return begin_to_shoot();
        default: return;
    }
}

void MetalBoss::choose_attack() {
    const int number = chance(16);
    number < (distance_x() < 0x5000 ? 12 : 6) ? begin_to_strike() : begin_to_shoot();
}

void MetalBoss::start_still(void (MetalBoss::*what)(), Step step) {
    start(what, step);
    it().set_speed(0, 0);
}

void MetalBoss::begin_to_wait() {
    if (it().health <= 0) return begin_to_break();
    start_still(&MetalBoss::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().more().own_29 = false;
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    if (it().level != 0 && (it().level == 1 ? chance(4) == 0 : chance(2) != 0)) choose();
}

void MetalBoss::wait() {
    it().timer = in_16_bits(it().timer - (sees_opponent(-28, -40, 64, 88) ? 2 : 1));
    if (it().timer >= 0) return;
    look_at_player();
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    choose();
}

void MetalBoss::begin_to_walk(int speed, Step step) {
    start_still(&MetalBoss::walk, step);
    go(speed);
    it().flags.repeats = true;
    it().timer = in_16_bits(chance(2) + 1);
}

void MetalBoss::walk() {
    if (ended() && --it().timer == 0) begin_to_wait();
}

void MetalBoss::begin_to_run() {
    start_still(&MetalBoss::run, walks);
    go(chance(128) + 0x180);
    it().flags.repeats = it().more().stands_firm = true;
    it().sprite.speed = 24;
    it().timer = in_16_bits(chance(2) + 3);
}

void MetalBoss::run() {
    if ((ended() || it().contact.wall_ahead) && --it().timer == 0) {
        end_attack();
        begin_to_wait();
    } else if (sees_opponent(-28, -40, 64, 88)) {
        end_attack();
        is_weakened() || it().level != 0 ? choose_attack() : begin_to_wait();
    }
}

void MetalBoss::end_attack() { it().more().stands_firm = false; }

void MetalBoss::choose_times(bool may_be_more) {
    it().path_step = 1;
    if (may_be_more) {
        const int number = around_.tools().random.next();
        it().path_step = number < 0x5555 ? 1 : number < 0xaaaa ? 2 : 3;
    }
    if (it().more().own_29) it().path_step = 1;
}

void MetalBoss::begin_to_strike() {
    start_still(&MetalBoss::draw_back_and_strike, draws_back);
    look_at_player();
    it().timer = in_16_bits(by_level(28, 22, 12, 8));
    it().count = in_16_bits(by_level(24, 16, 12, 8));
    strike(51);
    it().more().stands_firm = true;
    choose_times(it().level != 0 || is_weakened());
    around_.play(300);
    if (chance(4) == 0) {  // a strong one that takes longer
        std::int16_t& power = it().extra_power[ThingState::strike_box];
        power = in_16_bits(power + 70);
        it().path_step = it().path_time = 1;
        it().timer = in_16_bits(it().timer * 2 + 16);
        it().count = in_16_bits(it().count * 2);
    }
    it().charge = 0;
}

void MetalBoss::draw_back_and_strike() { it().step == draws_back ? draw_back() : strike_down(); }

void MetalBoss::draw_back() {
    it().speed.x = in_16_bits(it().age == 80 ? it().ahead(-0x600) : 0);
    if (!ended()) return;
    if (it().path_time != 0 && ++it().charge == by_level(28, 22, 12, 8)) {
        around_.play(801);
        take_own_colours();
        flicker(around_, it(), around_.data().flicker("metal-boss"), ColourFlicker::Kind::until_stopped);
    }
    if (--it().timer != 0) return;
    it().step = strikes;
    go(0x800);
}

// True if another strike follows at once
bool MetalBoss::goes_on_striking() {
    if (it().own_time != 0) {
        --it().own_time;
        choose_attack();
        return true;
    }
    if (--it().path_step == 0) {
        end_attack();
        return false;
    }
    look_at_player();
    it().timer = in_16_bits(by_level(28, 22, 12, 8));
    it().step = draws_back;
    return true;
}

void MetalBoss::strike_down() {
    it().speed.x = in_16_bits(it().age == 48 ? it().ahead(0xc00) : 0);
    if (it().age == 48) around_.play(301);
    if (it().age == 112) {
        const bool is_strong = it().path_time != 0;
        around_.play(is_strong ? 608 : 609);
        around_.shake(is_strong ? 4 : 3);
        dust(around_, it(), {24, 43});
        it().flags.looks_left = !it().flags.looks_left;
        dust(around_, it(), {-32, 43});
        it().flags.looks_left = !it().flags.looks_left;
        for (const int x : {24, 32}) debris(around_, it(), {x, 43}, Debris::Kind::any_of_three, Debris::Start::flies_up);
        if (goes_on_striking()) return;
    }
    if (ended() && --it().count == 0) begin_to_wait();
}

void MetalBoss::begin_to_shoot() {
    start_still(&MetalBoss::shoot, opens_mouth);
    look_at_player();
    it().timer = in_16_bits(by_level(28, 22, 12, 8));
    it().count = in_16_bits(by_level(24, 16, 12, 8));
    it().more().stands_firm = true;
    choose_times(it().level != 0);
}

void MetalBoss::shoot() {
    if (it().step == opens_mouth) {
        if (!ended()) return;
        it().step = shoots;
        around_.make(std::make_unique<MouthMissile>(around_, it(), Body::Pair{8, 8}));
        return;
    }
    if (it().age == 0x100) {
        if (it().own_time != 0) {
            --it().own_time;
            return choose_attack();
        }
        if (--it().path_step != 0) {
            it().step = opens_mouth;
            return;
        }
        end_attack();
    }
    if (ended()) begin_to_wait();
}

void MetalBoss::begin_to_break() {
    start(&MetalBoss::break_down, is_broken);
    it().flags.looks_left = false;
    around_.make(std::make_unique<MetalHead>(around_, &it()));
    it().set_speed(0, 0);
    take_own_colours();
    stop_flicker(around_, it());
}

void MetalBoss::break_down() {
    constexpr int large = 2;  // of the flashes
    if (it().timer % 4 == 0) {
        const int x = it().place.x + 0x1000 - chance(0x2000);
        flash_at(around_, &it(), {x, it().place.y + 0x1800 - chance(0x2000)}, {72, 1});
        around_.play(504);
        if (it().timer % 8 == 0) it().shake_time = 8;
    }
    if (it().timer++ != 32) return;
    around_.shake(7);
    around_.flash();
    flash(around_, &it(), {72, large});
    around_.play(505);
    begin_last_strike();
}

void MetalBoss::begin_last_strike() {
    start_still(&MetalBoss::send_fist, is_broken);
    it().timer = 4;
    it().count = 300;
    count_beaten(it(), place(), around_);
    it().more().unknown_14 = true;
}

// Once the player comes near
void MetalBoss::send_fist() {
    switch (it().step) {
        case is_broken:
            if (opponent().shows_in(place().x + place().area.x, place().y + place().area.y, place().area.width, place().area.height)) it().step = raises_fist;
            return;
        case raises_fist:
            if (--it().timer == 0) it().step = sends_fist;
            return;
        default:
            if (it().age == 0x70) around_.make(std::make_unique<MetalFist>(around_, &it()));
            if (ended()) start_still(&MetalBoss::do_nothing_more, is_empty);
    }
}

bool MetalHead::enter() {
    begin_as_look();
    give_picture(6, {125, 15});
    me().sprite.set_order(15);
    me().flags.stays_when_far = me().flags.is_still = me().flags.never_falls = me().flags.goes_through = me().flags.repeats = true;
    return true;
}

void MetalHead::behave() {
    const auto* const who = static_cast<const PlacedState*>(owner());
    if (who == nullptr) {
        me().flags.gone = true;
        return;
    }
    me().place = who->place;
    me().flags.looks_left = who->flags.looks_left;
    me().sprite.variant = who->step == 7 ? 16 : who->step == 8 ? 17 : 15;
}

bool MetalFist::enter() {
    begin_as_shot();
    if (!give_picture(10, {126, 8})) return false;
    me().flags.goes_through = me().flags.never_falls = me().flags.stays_when_far = me().flags.repeats = true;
    constexpr int speeds[]{0x600, 0x680, 0x700, 0x800};
    me().speed.x = in_16_bits(me().ahead(speeds[std::min<int>(static_cast<const PlacedState*>(maker())->level, 3)]));
    me().place.x += me().ahead(0x1400);
    me().place.y += 0x1000;
    strike(54);
    around_.play(401);
    return true;
}

int MouthMissile::speed_of(const ThingState* who) {
    constexpr int speeds[]{0x380, 0x400, 0x344, 0x440};
    if (who == nullptr || who->kind != ThingState::Kind::placed) return speeds[0];
    return speeds[std::min<int>(static_cast<const PlacedState*>(who)->level, 3)];
}

int MouthMissile::angle_to(const ThingState& goal) {
    const auto pixels = [](int distance) { return in_16_bits(distance >> 8); };
    return engine::direction(pixels(goal.place.x - me().place.x), pixels(goal.place.y - me().place.y)) >> 6;
}

void MouthMissile::go(int angle, int speed) {
    const auto at = static_cast<std::size_t>(angle & (engine::full_turn - 1));
    me().timer = in_16_bits(static_cast<int>(at));
    me().sprite.variant = static_cast<std::uint8_t>(((at + 64) & (engine::full_turn - 1)) >> 7);
    me().set_speed(engine::sine_wave()[at + engine::full_turn / 4] * speed >> 14, engine::sine_wave()[at] * speed >> 14);
}

bool MouthMissile::enter() {
    begin_as_shot();
    give_picture(25, {126, 0});
    put_before(from_);
    only_meets_strikes();
    around_.play(401);
    const auto& who = static_cast<const PlacedState&>(*maker());
    me().target = who.opponent;
    me().flags.looks_left = false;
    me().flags.never_falls = me().flags.repeats = true;
    const ThingState* const goal = around_.find(me().target);
    int angle = goal == nullptr ? 0 : angle_to(*goal);
    // Only a little up or down at first
    if (who.flags.looks_left)
        angle = std::clamp(angle, 0x1d0, 0x230);
    else if (angle >= 0x200 && angle <= 0x3d0)
        angle = 0x3d0;
    else if (angle >= 48 && angle <= 0x200)
        angle = 48;
    go(angle, speed_of(&who));
    strike(52);
    return true;
}

void MouthMissile::behave() {
    constexpr int waits = 8;
    constexpr int turn = 48;
    if (++me().count > waits) {
        if (const ThingState* const goal = around_.find(me().target); goal != nullptr) {
            me().count = 0;
            int angle = angle_to(*goal);
            const int away = std::abs(angle - me().timer);
            if (away >= turn && away <= engine::full_turn - turn)
                angle = me().timer + (((angle - me().timer) & (engine::full_turn - 1)) < engine::full_turn / 2 ? turn : -turn);
            go(angle, speed_of(owner()));
        }
    }
    me().flags.no_hits = false;
    if (me().flags.has_struck || me().contact.any()) burst();
}

void MouthMissile::hit_by(ThingState& other) {
    me().flags.has_struck = false;
    if ((strike_of(other) & strikes::sends_missiles_back) == 0) {
        me().contact = {.ground = true};
        me().flags.goes_next = true;
        return;
    }
    turn_against_others();
    me().set_speed(-me().speed.x, -me().speed.y);
    me().timer = in_16_bits((me().timer + engine::full_turn / 2) & (engine::full_turn - 1));
    me().target = me().owner;
    me().flags.no_hits = true;
    belongs_to(other);
}

}  // namespace game
