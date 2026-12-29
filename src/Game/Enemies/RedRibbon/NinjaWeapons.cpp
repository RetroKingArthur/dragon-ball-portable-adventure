#include "Game/Enemies/RedRibbon/NinjaWeapons.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/RedRibbon/Ninja.hpp"
#include "Game/Things/PlacedState.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>

namespace game {
namespace {
constexpr int weapons = 129;  // pictures
constexpr int ninja = 5;      // the character
constexpr int throws = 405;   // sounds
constexpr int sent_back = 212;
constexpr ThingState::Box box = ThingState::strike_box;

int part(int speed, int angle) { return speed * engine::sine_wave()[static_cast<std::size_t>(angle & (engine::full_turn - 1))] >> 14; }
void go(ThingState& thing, int speed, int angle) { thing.set_speed(part(speed, angle + engine::full_turn / 4), part(speed, angle)); }

const PlacedState* as_enemy(const ThingState* who) { return who != nullptr && who->kind == ThingState::Kind::placed ? static_cast<const PlacedState*>(who) : nullptr; }

int by_level(const ThingState& thrower, int first, int second, int third, int fourth) {
    const PlacedState* const enemy = as_enemy(&thrower);
    const int level = enemy == nullptr ? 0 : enemy->level;
    return level == 0 ? first : level == 1 ? second : level == 2 ? third : fourth;
}

// Those of a group are only half as strong
bool is_one_of_group(const ThingState* thrower) {
    const PlacedState* const enemy = as_enemy(thrower);
    return enemy != nullptr && enemy->variant != 0;
}
}  // namespace

bool ThrownBlade::enter() {
    const bool is_star = kind_ == Kind::star;
    const int number = is_star ? 47 : 48;
    const engine::AnimationName look{weapons, static_cast<std::uint8_t>(is_star ? 0 : 2)};
    begin_as_shot();
    if (is_from_player()) {
        take_next_place({0x700, 0x80, 25}, look);
        strike(number, box, Power::own);
        me().extra_power[box] = in_16_bits(me().extra_power[box] - (is_star ? 3 : 1));
        me().count = 1;
    } else {
        if (!give_picture(4, look)) return false;
        strike(number);
    }
    put_before(from_);
    if (is_star && maker()->contact.ground) me().place.y += (2 - chance(4)) * parts_of_pixel;
    only_meets_strikes();
    around_.play(throws);
    if (is_star && me().flags.can_be_struck && is_one_of_group(maker())) me().extra_power[box] >>= 1;
    fly_off();
    return true;
}

// From the air. The player's always take the steepest way.
int ThrownBlade::angle_downwards() {
    constexpr int steepest_left = 352;
    constexpr int steepest_right = 160;
    const bool to_the_left = maker()->flags.looks_left;
    if (!me().flags.can_be_struck) return to_the_left ? steepest_left : steepest_right;
    const ThingState* const goal = around_.find(static_cast<const PlacedState*>(maker())->opponent);
    const Body::Pair there = goal == nullptr ? around_.player().place : goal->place;
    const auto pixels = [](int distance) { return in_16_bits(distance >> 8); };
    const int angle = engine::direction(pixels(there.x - maker()->place.x), pixels(there.y - maker()->place.y)) >> 6;
    return to_the_left ? std::clamp(angle, steepest_left, 416) : std::clamp(angle, 96, steepest_right);
}

void ThrownBlade::fly_off() {
    const bool from_above = maker()->flags.falls || maker()->flags.never_falls;
    if (kind_ == Kind::star) {
        const int speed = by_level(*maker(), 0x380, 0x400, 0x480, 0x480);
        from_above ? go(me(), speed, angle_downwards()) : me().set_speed(me().ahead(speed), 0);
    } else {
        const int speed = by_level(*maker(), 0x600, 0x680, 0x700, 0x800);
        const int not_exactly = 16 - chance(32);
        if (from_above) {
            go(me(), speed, angle_downwards() + not_exactly);
            me().sprite.variant = 3;
        } else {
            go(me(), speed, not_exactly);
            me().speed.x = in_16_bits(me().ahead(me().speed.x));
        }
    }
    me().flags.goes_through = me().flags.never_falls = me().flags.repeats = true;
}

void ThrownBlade::hit_by(ThingState& other) {
    if (falls_) return;
    me().flags.has_struck = false;
    (strike_of(other) & strikes::sends_bullets_back) != 0 ? fly_back(other) : begin_to_fall();
}

void ThrownBlade::fly_back(ThingState& other) {
    const int speed = in_16_bits(me().speed.x * 2);
    around_.play(sent_back);
    me().owner = around_.name_of(other);
    me().flags.looks_left = !me().flags.looks_left;
    turn_against_others();
    go(me(), speed, 32 - chance(64));
    me().speed.x = in_16_bits(-me().speed.x);
    const bool is_knife = me().sprite.variant == 2 || me().sprite.variant == 3;
    if (!is_knife || (me().speed.y <= 96 && me().speed.y >= -96)) return;
    me().sprite.variant = 4;
    if (me().speed.y < 0) me().sprite.flags.upside_down = true;
}

void ThrownBlade::behave() {
    const bool is_players = me().flags.strikes && (falls_ || me().count != 0);
    if (is_players && around_.player().character != ninja) return me().vanish();  // the pictures are gone
    falls_ ? fall() : fly();
}

void ThrownBlade::fly() {
    ThingState::Flags& flags = me().flags;
    if (flags.has_struck) {
        flags.no_hits = flags.gone = true;
        flags.has_struck = flags.repeats = flags.ended = false;
    }
    if (!me().contact.any()) return;
    if (me().timer == 0) {
        if (around_.tools().random.next() == 0) {
            flags.gone = true;
            return;
        }
        if (chance(2) != 0) return begin_to_fall();
    }
    flags.holds_still = flags.no_hits = flags.is_still = true;
    if (++me().timer <= 16) return;
    flags.hidden = (me().timer & 2) != 0;
    if (me().timer > 32) flags.gone = true;
}

void ThrownBlade::begin_to_fall() {
    falls_ = true;
    me().kind = ThingState::Kind::look;
    me().gravity = 64;
    me().fastest_fall = 0x680;
    me().timer = 0;
    me().set_speed(0, 0);
    me().flags.falls = me().flags.goes_through = me().flags.no_hits = true;
    me().flags.never_falls = me().flags.repeats = false;
}

void ThrownBlade::fall() {
    constexpr int stays = 12;
    me().speed.x = in_16_bits(slowed(me().speed.x, 8));
    if (me().timer != 0) {
        if (++me().timer > stays) me().flags.hidden = (me().timer & 2) == 0;
    } else if (me().speed.y > 0 && me().contact.ground) {
        me().speed.y = -0x280;
        me().timer = 1;
    }
}

bool ReturningBlade::enter() {
    constexpr engine::AnimationName look{weapons, 5};
    begin_as_shot();
    if (is_from_player()) {
        take_next_place({0x700, 0x80, 25}, look);
        me().charge = static_cast<std::int8_t>(charge_);
    } else {
        if (!give_picture(4, look)) return false;
        me().charge = 3;
    }
    around_.play(throws);
    me().flags.goes_through = me().flags.never_falls = me().flags.stays_when_far = me().flags.repeats = true;
    me().speed.x = in_16_bits(me().ahead(by_level(*maker(), 0x400, 0x480, 0x500, 0x500)));
    me().place.x += me().ahead(0x1800);
    // Where it turns
    if (me().flags.can_be_struck) {
        const ThingState* const goal = around_.find(static_cast<const PlacedState*>(maker())->opponent);
        me().count = in_16_bits((goal == nullptr ? around_.player().place.x : goal->place.x) >> 8);
        strike_as_enemys(49, maker());
    } else {
        me().count = in_16_bits((me().place.x >> 8) + me().ahead(128));
        strike(49, box, Power::own);
        be_as_strong_as_charged();
    }
    return true;
}

void ReturningBlade::strike_as_enemys(int number, const ThingState* thrower) {
    strike(number);
    if (is_one_of_group(thrower)) me().extra_power[box] >>= 1;
}

void ReturningBlade::be_as_strong_as_charged() {
    const int charge = me().charge;
    const int more = charge == 0 ? 12 : charge == 1 ? 20 : charge == 2 ? 22 : 30;
    me().extra_power[box] = in_16_bits(me().extra_power[box] + more);
    if (charge != 0 && charge != 1) return;
    me().flags.stays_when_far = false;
    me().does[box] |= strikes::hard;
    me().push_y[box] = -0x200;
}

bool ReturningBlade::has_reached(bool on_the_way_back) {
    const int x = me().place.x >> 8;
    return me().flags.looks_left != on_the_way_back ? x <= me().count : x >= me().count;
}

void ReturningBlade::behave() {
    constexpr int fastest = 0x600;
    if (me().flags.strikes && around_.player().character != ninja) return me().vanish();
    if (me().speed.x > fastest || me().speed.x < -fastest) {
        me().speed.x = me().speed.x > 0 ? fastest : -fastest;
        me().acceleration.x = 0;
    }
    switch (me().timer) {
        case goes:
            if (me().charge <= 1 || !has_reached(false)) return;
            me().timer = slows_down;
            me().acceleration.x = in_16_bits(me().ahead(-40));
            return;
        case slows_down:
            if (me().ahead(me().speed.x) >= 0) return;
            me().timer = comes_back;
            me().flags.can_be_struck ? strike_as_enemys(50, owner()) : strike(50, box, Power::own);
            return;
        default:
            if (has_reached(true)) me().flags.stays_when_far = false;
    }
}

namespace {
constexpr engine::AnimationName wood_flies{128, 26};
constexpr engine::AnimationName wood_lies{128, 27};
}  // namespace

bool WoodInstead::enter() {
    begin_as_shot();
    if (!give_picture(12, wood_flies)) return false;
    me().kind = ThingState::Kind::look;
    me().gravity = 64;
    me().fastest_fall = 0x680;
    me().flags.goes_through = me().flags.falls = me().flags.repeats = true;
    me().set_speed(me().ahead(-0x2a0), -0x440);
    me().place.y -= 0xc00;
    if (is_one_of_group(maker()))
        me().flags.stays_when_far = true;
    else
        me().count = 1;
    return true;
}

// That of a group stays on the ground, which is always at the same height where they fight
void WoodInstead::behave() {
    constexpr int ground = 0x15e00;
    me().speed.x = in_16_bits(slowed(me().speed.x, 8));
    if (me().count != 0 || me().sprite.variant != wood_flies.variant || me().speed.y <= 0 || me().place.y <= ground) return;
    me().place.y = ground;
    me().set_speed(0, 0);
    me().flags.never_falls = me().flags.is_still = true;
    me().flags.falls = false;
    me().sprite.variant = wood_lies.variant;
}

bool HidingPlace::enter() {
    begin_as_shot();
    if (!give_picture(20, {weapons, 6}, InOrder{24})) return false;
    me().kind = ThingState::Kind::look;
    me().gravity = 64;
    me().fastest_fall = 0x680;
    me().flags.goes_through = me().flags.no_hits = me().flags.is_still = me().flags.stays_when_far = true;
    me().place.y += 0x1600;
    return true;
}

void HidingPlace::behave() {
    if (ThingState* const who = owner(); who != nullptr) {
        if (Ninja::hides(static_cast<const PlacedState&>(*who))) return;
        who->flags.hidden = false;
    }
    me().vanish();
}

}  // namespace game
