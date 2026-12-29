#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/PlacedState.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
constexpr int flames = 133;  // animations
constexpr int bombs = 138;
constexpr int round_robot = 8;  // characters
constexpr int walker_robot = 9;
constexpr std::uint32_t was_in_the_air = 1u << 28;
}  // namespace

bool MuzzleFlame::enter() {
    begin_as_shot();
    if (!give_picture(4, {flames, 3}, InOrder{plan_.order})) return false;
    ThingState::Flags& flags = me().flags;
    flags.goes_through = flags.no_hits = flags.is_still = flags.never_falls = flags.stays_when_far = flags.repeats = true;
    return true;
}

void MuzzleFlame::behave() {
    const auto* const machine = static_cast<const PlacedState*>(owner());
    if (machine == nullptr || machine->step != plan_.step) return me().vanish();
    me().flags.looks_left = machine->flags.looks_left;
    me().place = machine->place;
    put_before(plan_.from);
}

bool FlameBall::look_as_players() {
    const bool is_walker = around_.player().character == walker_robot;
    take_next_place({is_walker ? 0xc80u : 0xb40u, 0x200, 4}, {flames, static_cast<std::uint8_t>(plan_.kind)});
    if (plan_.kind == Kind::spark)
        me().flags.no_hits = true;
    else
        around_.play(504);
    strike(plan_.strike, ThingState::strike_box, Power::own);
    std::int16_t& power = me().extra_power[ThingState::strike_box];
    power = in_16_bits((power >> 2) + 10);
    return true;
}

bool FlameBall::look_as_enemys() {
    const bool is_spark = plan_.kind == Kind::spark;
    if (!is_spark) around_.play(504);
    if (!give_picture(is_spark ? 4 : 16, {flames, 0})) return false;
    if (is_spark) me().sprite.set_order(6);
    me().sprite.variant = static_cast<std::uint8_t>(plan_.kind);
    if (is_spark)
        me().flags.no_hits = true;
    else
        strike(plan_.strike);
    return true;
}

bool FlameBall::enter() {
    begin_as_shot();
    if (!(is_from_player() ? look_as_players() : look_as_enemys())) return false;
    put_before(plan_.from);
    me().flags.goes_through = me().flags.never_falls = true;
    if (is_from_player() && around_.player().character != walker_robot)
        me().set_speed(maker()->ahead(0x480), 0);
    else
        aim();
    stray();
    return true;
}

// In pixels
Body::Pair FlameBall::way_to_goal() {
    const ThingState* goal = nullptr;
    if (is_from_player()) {
        goal = around_.find(around_.nearest_enemy());
        const int away = goal == nullptr ? 0 : maker()->ahead(goal->place.x - maker()->place.x);
        if (goal == nullptr || away < 0) return {maker()->ahead(40), 40};
    } else {
        goal = around_.find(static_cast<const PlacedState*>(maker())->opponent);
    }
    return {(goal->place.x - me().place.x) >> 8, (goal->place.y - me().place.y) >> 8};
}

void FlameBall::aim() {
    constexpr int half_turn = engine::full_turn / 2;
    constexpr int straight_up = engine::full_turn * 3 / 4;
    constexpr int lowest = 224;
    const Body::Pair way = way_to_goal();
    int angle = engine::direction(in_16_bits(way.x), in_16_bits(way.y)) >> 6;
    if (me().flags.looks_left)
        angle = angle >= straight_up ? half_turn - lowest : std::clamp(angle, half_turn - lowest, half_turn + plan_.steepest);
    else if (angle >= straight_up)
        angle = std::max(angle, engine::full_turn - plan_.steepest);
    else
        angle = std::min(angle, lowest);
    const int speed = plan_.speed + (chance(2) != 0 ? 0x100 : 0);
    const auto at = static_cast<std::size_t>(angle);
    me().set_speed(engine::sine_wave()[at + engine::full_turn / 4] * speed >> 14, engine::sine_wave()[at] * speed >> 14);
}

// It leaves its way a little and comes back to it
void FlameBall::stray() {
    struct Bend {
        Body::Pair speed;
        Body::Pair acceleration;
    };
    constexpr Bend bends[]{{{0x180, 0}, {-32, 0}}, {{0, 0x180}, {0, -32}}, {{0, -0x180}, {0, 32}}, {{-0x180, 0}, {32, 0}},
                           {{0x280, 0}, {-48, 0}}, {{0, 0x280}, {0, -32}}, {{0, -0x280}, {0, 48}}, {{-0x280, 0}, {32, 0}}};
    const Bend& bend = bends[chance(8)];
    me().set_speed(me().speed.x + bend.speed.x, me().speed.y + bend.speed.y);
    me().set_acceleration(bend.acceleration.x, bend.acceleration.y);
}

void FlameBall::behave() {
    if (plan_.flickers && plan_.kind != Kind::spark) me().flags.no_hits = ((me().age >> 4) & 1) != 0;
    if (!me().flags.ended && !me().contact.ground) return;
    me().vanish();
    me().flags.no_hits = true;
}

bool RoundBomb::enter() {
    constexpr engine::AnimationName bomb{bombs, 8};
    begin_as_shot();
    me().set_box({-8, -16, 8, -4});
    if (is_from_player())
        me().sprite.set_up(ThingSprite::first_tile + 0x900, 9, bomb, 2, {.priority = 2});
    else if (!give_picture(9, bomb))
        return false;
    put_before(plan_.from);
    me().set_speed(me().ahead(plan_.speed.x), plan_.speed.y);
    me().gravity = 0x60;
    me().fastest_fall = 0x500;
    me().flags.falls = true;
    me().flags.goes_through = false;
    for (const ThingState::Box box : {ThingState::body_box, ThingState::strike_box}) {
        me().does[box] = 0;
        me().nothing_from[box] = 0x402;
    }
    me().timer = me().sprite.palette;
    return true;
}

void RoundBomb::hit_by(ThingState& other) {
    me().flags.has_struck = false;
    if (around_.level().mode.is_easier) {
        const int push = other.push_y[other.flags.uses_strike ? ThingState::strike_box : ThingState::body_box];
        me().flags.looks_left = other.flags.looks_left;
        me().speed.x = in_16_bits(me().ahead(0x200));
        if (push < 0) {
            me().speed.y = in_16_bits(push);
            me().flags.falls = true;
        }
    }
    me().flags.guards = true;
}

void RoundBomb::touch_ground() {
    constexpr int too_slow = 0x80;
    me().speed.x = in_16_bits(slowed(me().speed.x, 16));
    if ((me().more_flags & was_in_the_air) == 0) return;
    if (std::abs(me().speed.y) < too_slow) {
        me().speed.y = 0;
    } else {
        me().speed.y = in_16_bits(-me().speed.y >> 1);
        me().flags.falls = true;
    }
}

void RoundBomb::burn_down() {
    constexpr int bright = 3;  // a palette
    ++me().count;
    if (me().count > 180) {
        around_.make(std::make_unique<Explosion>(around_, me(), 97));
        me().flags.gone = true;
    } else if (me().count > 60) {
        const int blinks = me().count > 120 ? 2 : 4;
        me().sprite.palette = static_cast<std::uint8_t>((me().count & blinks) != 0 ? bright : me().timer);
    }
}

void RoundBomb::behave() {
    if (me().flags.strikes && around_.player().character != round_robot) return me().vanish();
    if (me().contact.wall_ahead || me().contact.wall_behind) me().speed.x = in_16_bits(-me().speed.x);
    if (me().contact.ground)
        touch_ground();
    else
        me().more_flags |= was_in_the_air;
    burn_down();
}

}  // namespace game
