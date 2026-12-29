#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

#include <utility>

namespace game {
namespace {

constexpr int dust = 13;
constexpr int dust_ahead = 14;
constexpr int ahead = 10;
constexpr std::uint32_t blow_ends = found::breaks_guard | found::has_hit | found::blow_is_over | found::blow_was_weaker;

}  // namespace

bool StormMoves::start(Fighter& me, int what) {
    switch (what) {
        case act::storm: start_storm(me); return true;
        case act::end_storm: start_end(me); return true;
        case act::vanish: start_vanish(me); return true;
        default: return false;
    }
}

bool StormMoves::step(Fighter& me) {
    switch (me.state) {
        case act::storm: step_storm(me); return true;
        case act::end_storm: step_end(me); return true;
        case act::vanish: step_vanish(me); return true;
        default: return false;
    }
}

void StormMoves::start_storm(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    me.state = act::storm;
    moves_.show_special(me, sheet.storm.begins);
    if (sheet.storm_has_own_time) {
        me.counter = sheet.storm.steps;
    } else {
        me.change_x = 0;
        me.counter += sheet.storm.steps;
    }
}

// After his blow has met something
void StormMoves::follow(Fighter& me) {
    const int ends = moves_.sheet(me).storm.ends;
    if (me.remembered != 0) {
        me.orders = std::exchange(me.remembered, 0);
        moves_.start(me, act::strike);
        if (me.state == act::end_blow) me.show(ends);
    } else {
        moves_.start(me, act::end_blow);
        me.show(ends);
    }
    me.y = FighterMoves::floor_y;
}

bool StormMoves::react(Fighter& me) {
    if (me.has(found::is_hit)) {
        me.y = FighterMoves::floor_y;
        moves_.be_struck(me);
    } else if (me.has(found::guard_was_hit)) {
        me.y = FighterMoves::floor_y;
        moves_.start(me, act::hold_out);
    } else if (me.has(blow_ends)) {
        follow(me);
    } else {
        return false;
    }
    return true;
}

void StormMoves::step_storm(Fighter& me) {
    if (me.wants(order::strike)) me.remembered = me.orders;
    if (me.has(found::breaks_guard)) {
        me.begin(moves_.speeds(FighterSheets::after_broken_guard));
        moves_.effect_at_feet(dust_ahead, me, FighterMoves::Turned::against_him, ahead);
        moves_.effect_at_feet(dust, me, FighterMoves::Turned::as_he);
    }
    if (!react(me)) {
        me.attacks = true;
        if (--me.counter == 0) {
            moves_.start(me, act::end_storm);
            moves_.animate(me);
            return;
        }
    }
    if (moves_.animate(me)) return;
    me.show(moves_.sheet(me).storm.goes_on);
    moves_.animate(me);
}

void StormMoves::start_end(Fighter& me) {
    constexpr int steps_down = 203;
    const FighterSheet& sheet = moves_.sheet(me);
    const int speed = me.speed_x;
    me.state = act::end_storm;
    moves_.show_special(me, sheet.storm.ends);
    me.y = FighterMoves::floor_y;
    me.begin(sheet.speeds[FighterSheet::end_storm]);
    me.speed_x = speed;
    moves_.sound(steps_down);
    moves_.effect_at_feet(dust_ahead, me, FighterMoves::Turned::as_he, ahead);
}

void StormMoves::step_end(Fighter& me) {
    if (moves_.sheet(me).storm_has_own_time) {
        if (me.wants(order::strike)) me.remembered = me.orders;
        if (me.has(blow_ends))
            follow(me);
        else
            me.attacks = true;
    }
    if (me.has(FighterMoves::struck)) moves_.be_struck(me);
    if (moves_.animate(me)) return;
    moves_.start(me, act::stand);
    moves_.animate(me);
}

void StormMoves::start_vanish(Fighter& me) {
    constexpr int distance = 40 * 256;
    constexpr int energy = 128;
    constexpr int steps = 30;
    constexpr int vanishes = 303;
    const Fighter& other = moves_.other(me);
    me.from_x = me.x;
    me.from_y = me.y;
    me.to_x = other.x - other.direction() * distance;
    me.to_y = me.y;
    me.remembered = 0;
    me.energy -= energy;
    me.begin(moves_.speeds(FighterSheets::still));
    me.counter = steps;
    me.state = act::vanish;
    me.has_no_body = true;
    moves_.sound(vanishes);
}

void StormMoves::step_vanish(Fighter& me) {
    me.weight = FighterSight::not_there;
    me.remembered |= me.orders & (order::dash_forward | order::strike | order::let_go);
    if (me.counter <= 0) {
        const std::uint32_t remembered = me.remembered;
        moves_.start(me, act::stand);
        me.remembered = remembered;
        moves_.animate_on(me);
    } else {
        // Two steps here, two steps there
        const bool is_here = (me.counter & 2) != 0;
        me.has_no_body = true;
        me.x = is_here ? me.from_x : me.to_x;
        me.y = is_here ? me.from_y : me.to_y;
        --me.counter;
    }
    moves_.face_other(me);
}

}  // namespace game
