// The machine above the picture: it flies up, aims at the player from there and comes down again.
#include "Game/Enemies/PilafsMachines/BattleJacket.hpp"

#include "Game/Enemies/PilafsMachines/BattleJacketWeapons.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int takes_off = 402;  // sounds
constexpr int comes_down_on_feet = 403;
constexpr int bursts = 505;
constexpr int crashes = 610;

}  // namespace

void BattleJacket::begin_to_fly_up() {
    start(&BattleJacket::fly_up, crouches);
    look_at_player();
    it().speed.x = 0;
    set_weight(0, 0x300);
    it().more().stands_firm = true;
    it().timer = 32;
    show_anger();
}

void BattleJacket::go_to_column(int left, int right) {
    const int x = it().sprite.x;
    if (x >= left && x <= right) return slow_down(64);
    go_faster(x < left ? 32 : -32, 0x120);
}

void BattleJacket::fly_up() {
    switch (it().step) {
        case crouches:
            if (!ended()) return;
            it().step = rises;
            it().flags.repeats = it().flags.falls = true;
            it().speed.y = -0x620;
            around_.play(takes_off);
            return;
        case rises:
            if (it().contact.ceiling) it().flags.no_hits = it().flags.goes_through = true;
            if (it().sprite.y >= -48) return;
            it().flags.no_hits = it().flags.repeats = true;
            it().flags.looks_left = false;
            it().step = flies;
            it().speed.y = 0x180;
            it().more().stands_firm = false;
            return calm_down_again();
        case flies:
            go_to_column(124, 140);
            if (it().sprite.y <= 64) return;
            it().speed.y = 0;
            return begin_to_float();
        default: return;
    }
}

void BattleJacket::begin_to_float() {
    start(&BattleJacket::float_above, flies);
    it().set_speed(0, 0);
    it().flags.falls = it().flags.repeats = true;
    set_weight(0, 0x300);
    it().timer = 32;
}

void BattleJacket::float_above() {
    if (it().step != flies) return;
    if (it().sprite.y > 64) it().speed.y = 0;
    go_to_column(124, 140);
    go_to_column(56, 72);
    if (it().sprite.x < 33 || it().sprite.x > 207 || --it().timer >= 0) return;
    it().set_speed(0, 0);
    // It likes to change between them
    const bool changes = chance(16) < 10;
    changes == it().more().own_29 ? begin_big_missile() : begin_to_aim();
}

void BattleJacket::begin_to_aim() {
    it().more().own_29 = true;
    start(&BattleJacket::aim, aims);
    it().set_speed(0, 0);
    it().flags.falls = true;
    it().path_step = 3;
    it().path_time = static_cast<std::uint8_t>(by_level(12, 10, 8, 8));
    it().count = in_16_bits(chance(2));
}

void BattleJacket::move_mark() {
    const auto follow = [](int& place, int& speed, int goal) {
        constexpr int near_enough = 0x400;
        constexpr int fastest = 0x260;
        if (place > goal + near_enough)
            speed = std::max(speed - 48, -fastest);
        else if (place < goal - near_enough)
            speed = std::min(speed + 48, fastest);
        else
            speed = slowed(speed, 18);
    };
    follow(mark_.x, mark_speed_.x, opponent().place.x);
    follow(mark_.y, mark_speed_.y, opponent().place.y);
    mark_ = {mark_.x + mark_speed_.x, mark_.y + mark_speed_.y};
    if (mark_speed_.x == 0 && mark_speed_.y == 0) it().timer = in_16_bits(it().timer - 3);
}

void BattleJacket::send_small_missile() {
    const bool is_fast = is_strong();
    const int steps = is_fast ? 4 : 5;  // two to this power
    const Body::Pair speed{it().ahead((mark_.x - it().place.x) >> steps), (mark_.y - it().place.y) >> steps};
    around_.make(std::make_unique<SmallMissile>(around_, it(), SmallMissile::Plan{.speed = speed, .is_fast = is_fast}));
}

void BattleJacket::aim() {
    constexpr int moment = 64;  // of the animation
    switch (it().step) {
        case aims:
            if (it().age == moment) {
                mark_ = opponent().place;
                mark_speed_ = {};
                around_.make(std::make_unique<AimMark>(around_, it(), *this));
                it().timer = is_strong() && it().count != 0 ? 32 : 64;
            }
            if (!ended()) return;
            move_mark();
            if (--it().timer >= 0) return;
            mark_speed_ = {};
            it().step = is_sure;
            it().flags.repeats = true;
            return;
        case is_sure:
            if (--it().path_time != 0) return;
            it().step = sends_small_one;
            it().flags.repeats = false;
            return;
        case sends_small_one:
            if (it().age == moment) send_small_missile();
            if (!ended()) return;
            if (it().path_step == 0) {
                it().step = stops_aiming;
                return;
            }
            it().path_time = static_cast<std::uint8_t>(by_level(12, 10, 8, 8));
            --it().path_step;
            it().step = aims;
            return;
        default:
            if (ended()) begin_to_come_down();
    }
}

void BattleJacket::begin_big_missile() {
    it().more().own_29 = false;
    start(&BattleJacket::use_big_missile, loads);
    it().set_speed(0, 0);
    it().flags.falls = true;
    it().target = ThingName::nobody;
}

void BattleJacket::use_big_missile() {
    switch (it().step) {
        case loads:
            if (ended()) it().step = sends_big_one;
            return;
        case sends_big_one:
            if (it().age == 64) {
                const ThingState* const missile = around_.make(std::make_unique<BigMissile>(around_, it(), Body::Pair{0, -16}, this));
                it().target = missile == nullptr ? ThingName::nobody : around_.name_of(*missile);
            }
            if (ended() && it().target == ThingName::nobody) it().step = has_sent;
            return;
        case has_sent:
            if (ended()) begin_to_come_down();
            return;
        case is_hit_from_above:
            if (++it().timer > 24) begin_to_come_down();
            return;
        default: return;
    }
}

void BattleJacket::be_hit_by_own(ThingState& missile) {
    const int lost = missile.extra_power[ThingState::strike_box] - it().defence;
    it().health = in_16_bits(it().health - lost);
    around_.show_hit(missile, {0, 0}, lost, false);
    around_.shake(4);
    it().shake_time = 8;
    it().step = is_hit_from_above;
    around_.play(bursts);
    if (it().health > 0) return;
    const int points = around_.data().points(place().kind);
    around_.player().points += points;
    around_.show_won(missile, {0, 0}, points, false);
    begin_to_explode();
}

void BattleJacket::begin_to_come_down() {
    start(&BattleJacket::come_down, flies);
    look_at_player();
    it().set_speed(0, -0x200);
    it().flags.falls = it().flags.repeats = true;
    set_weight(0, 0x300);
}

void BattleJacket::come_down() {
    switch (it().step) {
        case flies:
            if (it().sprite.y >= -48 && !it().contact.ceiling) return;
            it().flags.no_hits = it().flags.goes_through = false;
            it().speed.y = 0;
            it().step = falls;
            return set_weight(64, 0x500);
        case falls:
            if (!stands()) return;
            around_.play(comes_down_on_feet);
            return land(crashes);
        case has_landed:
            if (ended()) begin_to_wait();
            return;
        default: return;
    }
}

}  // namespace game
