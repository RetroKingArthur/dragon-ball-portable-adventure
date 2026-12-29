#include "Game/Enemies/RedRibbon/BluePowers.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Levels/Ground.hpp"
#include "Game/Things/PlacedState.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/ThingData.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace game {
namespace {
constexpr int pictures = 139;  // of the general, as an enemy and as the player
constexpr int huge_stone = 152;
constexpr int round_stone = 40;  // the next one is the other stone
constexpr int broken_stone = 42;
constexpr int strike_of_wave = 74;

bool shows_one_of(const ThingState& who, int first, int last) { return who.sprite.variant >= first && who.sprite.variant <= last; }
}  // namespace

bool StrangeLight::enter() {
    constexpr engine::AnimationName light{pictures, 43};
    constexpr int with_stones = 24;  // the pictures from here on
    begin_as_look();
    me().flags.is_still = me().flags.goes_through = me().flags.stays_when_far = me().flags.goes_with_owner = true;
    if (maker()->kind == ThingState::Kind::player)
        me().sprite.set_up(ThingSprite::first_tile + 0x700, 9, light, 2, {.priority = 2});
    else if (!give_picture(9, light, Colours::own))
        return false;
    if (maker()->sprite.variant >= with_stones) me().sprite.variant = 44;
    around_.play(409);
    return true;
}

bool FreezingWave::enter() {
    begin_as_shot();
    me().set_picture_box(ThingState::strike_box, {-100, -64, 100, 64});
    strike(strike_of_wave);
    me().flags.goes_through = me().flags.stays_when_far = me().flags.is_still = true;
    me().timer = 4;
    around_.tools().display.begin_squares(0b1110, me().timer + 1);
    return true;
}

void FreezingWave::leave() {
    around_.tools().display.end_squares(0b1110);
    Helper::leave();
}

void FreezingWave::behave() {
    if (me().timer != 0) --me().timer;
    around_.tools().display.set_squares(me().timer + 1);
    const ThingState* const who = owner();
    if (who == nullptr || who->sprite.animation != pictures || !shows_one_of(*who, 20, 22)) {
        me().flags.gone = true;
        return;
    }
    me().place = {who->place.x + who->ahead(100 * parts_of_pixel), who->place.y};
}

bool StrangeStone::is_held() {
    const ThingState* const who = owner();
    return who != nullptr && shows_one_of(*who, 21, 30);
}

bool StrangeStone::enter() {
    begin_as_shot();
    me().top = static_cast<std::int8_t>(kind_);  // the original keeps it there, so that it changes where a stone touches a wall
    if (is_from_player())
        look_as_players();
    else
        look_as_enemys();
    me().timer = in_16_bits(waiting_time());
    me().sprite.set_order(15);
    if (kind_ == Kind::comes_from_side) {
        me().place.x = (around_.camera().x + (me().flags.looks_left ? 248 : -8)) * parts_of_pixel;
        me().place.y -= number_ * parts_of_pixel;
        me().place.y += 0x800 - chance(0x1000);
        begin_to_fly();
    } else {
        find_place();
        me().place.y = around_.camera().y * parts_of_pixel - chance(0x4000);
        me().place.x += 0x800 - chance(0x1000);
        fall_from_above();
    }
    return true;
}

void StrangeStone::look_as_players() {
    if (kind_ == Kind::huge) return me().sprite.set_up(ThingSprite::first_tile + 0x820, 9, {huge_stone, 0}, 2, {.priority = 2});
    take_next_place({0x820, 0x120, 7}, {pictures, round_stone});
    me().sprite.variant = static_cast<std::uint8_t>(me().sprite.variant + chance(2));
}

void StrangeStone::look_as_enemys() {
    if (kind_ == Kind::huge) {
        me().flags.looks_left = false;
        give_picture(100, {huge_stone, 0});
        return only_meets_strikes();
    }
    give_picture(9, {pictures, round_stone});
    me().sprite.variant = static_cast<std::uint8_t>(me().sprite.variant + chance(2));
}

// Until it falls
int StrangeStone::waiting_time() {
    constexpr int longer_for_huge = 44;
    if (is_from_player()) return kind_ == Kind::huge ? me().timer + 24 + number_ * 8 : me().timer + 12 + number_ * 8;
    const bool is_strong = static_cast<const PlacedState*>(maker())->level != 0;
    const int first = is_strong ? 12 : 24;
    if (kind_ == Kind::flies_to_him) return first + 56;
    const int time = first + 24 + (is_strong ? number_ / 2 : number_) * 32;  // two at a time
    return kind_ == Kind::huge ? time + longer_for_huge : time;
}

void StrangeStone::find_place() {
    constexpr std::array<int, 4> of_player{48, 24, 96, 72};
    constexpr std::array<int, 8> of_enemy{48, -24, 168, 120, 24, 96, 144, 72};
    constexpr int beside = 0x6000;
    if (kind_ != Kind::huge) {
        const auto which = static_cast<std::uint32_t>(number_) + around_.level().steps;
        me().place.x += me().ahead((is_from_player() ? of_player[which % of_player.size()] : of_enemy[which % of_enemy.size()]) * parts_of_pixel);
        return;
    }
    const ThingState* const who = is_from_player() ? around_.find(around_.nearest_enemy()) : goal();
    if (who == nullptr) {
        me().place.x += maker()->ahead(beside);
        return;
    }
    me().place.x = who->place.x;
    if (number_ != 0) me().place.x += who->sprite.x < 120 ? beside : -beside;
}

// Of an enemy: the one he fights against
ThingState* StrangeStone::goal() { return around_.find(static_cast<const PlacedState*>(owner())->opponent); }

void StrangeStone::behave() {
    switch (does_) {
        case Does::hangs: return hang();
        case Does::flies_across: return fly_across_from_side();
        case Does::breaks:
            if (!me().flags.ended) return;
            me().vanish();
            me().flags.no_hits = true;
    }
}

void StrangeStone::fall_from_above() {
    me().flags.never_falls = me().flags.stays_when_far = me().flags.goes_through = me().flags.repeats = true;
    does_ = Does::hangs;
    // How far above him it stops. It is kept as the left side of its box, see `enter`
    int height = chance(16) + (kind_ == Kind::flies_to_him ? 80 : 64);
    if (me().flags.strikes && kind_ == Kind::huge) height += 48;
    me().set_speed(0, 0);
    me().speed.y = in_16_bits(chance(256) + (me().flags.strikes ? 0x400 : 0x200));
    me().left = static_cast<std::int8_t>(height);
    me().does[ThingState::strike_box] = 0;
}

void StrangeStone::hang() {
    if (me().timer <= 0 || !is_held()) {
        if (me().flags.strikes && !is_held()) return break_up();
        if (me().count <= waits) let_loose();
    }
    switch (me().count) {
        case comes_down: go_down(); break;
        case waits: {
            --me().timer;
            me().speed.y = in_16_bits(around_.data().hovering(me().timer >> 3));
            constexpr int soon = 16;
            if (kind_ == Kind::falls_on_him && owner() != nullptr && me().timer > soon && std::abs(goal()->place.x - me().place.x) < 0x1000) me().timer = soon;
            break;
        }
        case trembles: tremble(); break;
        case falls_down:
            if (kind_ == Kind::huge) {
                fall_huge();
                break;
            }
            if (me().charge != 0 && me().contact.any()) return break_up();
            if (!me().contact.any()) me().charge = 1;
            break;
        case falls_through: me().speed.y = std::min<std::int16_t>(me().speed.y, 0x700); break;
        default: break;
    }
    if (kind_ != Kind::huge && (me().flags.guards || me().flags.has_struck)) break_up();
}

void StrangeStone::let_loose() {
    const int variant = me().sprite.variant;
    const int number = variant == 0 ? 73 : variant == round_stone ? 71 : 72;
    me().flags.stays_when_far = false;
    me().count = trembles;
    me().timer = 0;
    if (!me().flags.strikes) return strike(number);
    strike(number, ThingState::strike_box, Power::own);
    std::int16_t& power = me().extra_power[ThingState::strike_box];
    power = in_16_bits(power + (variant == 0 ? 70 : 10));
}

void StrangeStone::go_down() {
    --me().timer;
    const ThingState* const who = owner();
    if (who == nullptr || me().place.y <= who->place.y - me().left * parts_of_pixel) return;
    me().count = waits;
    if (me().flags.strikes) me().flags.stays_when_far = false;
}

void StrangeStone::tremble() {
    constexpr int steps = 8;
    me().speed.y = 0;
    me().shake_x = me().shake_y = static_cast<std::int8_t>(around_.data().shaking(me().timer & 7));
    if (++me().timer <= steps) return;
    me().shake_x = me().shake_y = 0;
    me().count = falls_down;
    come_loose();
}

void StrangeStone::come_loose() {
    if (const auto* const who = static_cast<const PlacedState*>(owner()); kind_ == Kind::flies_to_him && who != nullptr) {
        constexpr std::array<int, 4> speeds{0x300, 0x380, 0x400, 0x400};
        const auto pixels = [](int distance) { return in_16_bits(distance >> 8); };
        const ThingState& him = *goal();
        const int speed = speeds[std::min<std::size_t>(who->level, 3)];
        const auto angle = static_cast<std::size_t>(engine::direction(pixels(him.place.x - me().place.x), pixels(him.place.y - me().place.y)) >> 6);
        me().set_speed(engine::sine_wave()[angle + engine::full_turn / 4] * speed >> 14, engine::sine_wave()[angle] * speed >> 14);
        return;
    }
    me().speed.y = 0x200;
    me().gravity = 96;
    me().fastest_fall = 0x700;
    me().flags.never_falls = false;
    me().flags.falls = true;
}

// It comes to the ground, jumps up a little and falls through it
void StrangeStone::fall_huge() {
    me().speed.y = std::min<std::int16_t>(me().speed.y, 0x700);
    if (!around_.ground_around(me()).wall_ahead(me().body(), 0, 42)) {
        me().charge = 1;
        return;
    }
    if (me().charge != 0) {
        around_.play(403);
        me().speed.y = -0x200;
        me().flags.stays_when_far = false;
        around_.shake(4);
        me().count = falls_through;
    }
    if (me().flags.has_struck) me().flags.no_hits = true;
}

void StrangeStone::begin_to_fly() {
    me().flags.never_falls = me().flags.stays_when_far = me().flags.goes_through = me().flags.repeats = true;
    does_ = Does::flies_across;
    const int speed = chance(0x800) + 0x600;
    me().set_speed(me().ahead(speed), 0x80 - chance(0x100));
    strike(me().sprite.variant == round_stone ? 71 : 72);
    me().timer = 12;
    me().count = 0;
}

// Walls do not count until it has been in the open for some steps
void StrangeStone::fly_across_from_side() {
    constexpr int in_the_open = 4;
    if (!me().contact.any()) {
        ++me().charge;
        if (me().charge > in_the_open) me().count = 1;
    }
    if (me().timer != 0 && --me().timer == 0) me().flags.stays_when_far = false;
    if (!is_held()) {
        if (!me().flags.can_be_struck) return break_up();
        fall_from_above();
        me().timer = 0;
        me().count = trembles;
        return;
    }
    if (me().flags.guards || me().flags.has_struck || (me().timer == 0 && me().contact.any() && me().count != 0)) break_up();
}

void StrangeStone::break_up() {
    constexpr int colours = 6;
    me().flags.falls = me().flags.stays_when_far = me().flags.no_hits = true;
    me().flags.repeats = me().flags.ended = false;
    if (me().sprite.animation == huge_stone)
        me().flags.hidden = true;
    else
        me().sprite.variant = broken_stone;
    does_ = Does::breaks;
    me().set_speed(0, 0);
    if (!around_.level().mode.small_fry) debris(around_, me(), {}, Debris::Kind::any_of_three, Debris::Start::flies_up, colours);
    around_.play(609);
    if (me().flags.strikes) me().flags.gone = true;
}

void StrangeStone::hit_by(ThingState& other) {
    me().set_speed(0, 0);
    me().flags.no_hits = me().flags.guards = true;
    flash_at(around_, &me(), meeting_point(other), {69, 0});
    around_.play(chance(2) != 0 ? 204 : 205);
}

}  // namespace game
