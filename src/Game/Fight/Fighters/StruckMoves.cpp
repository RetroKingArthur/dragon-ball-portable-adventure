#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

namespace game {
namespace {

constexpr int behind = 7;  // the other one is drawn over him
constexpr int heavy = 1;
constexpr int energy_for_a_hit = 16;
constexpr int guard_waits = 10;

constexpr int lies = 39;
constexpr int touches_down = 40;
constexpr int steps_down = 203;
constexpr int falls_down = 208;
constexpr int dust = 13;
constexpr int falls_shake = 4;

}  // namespace

bool StruckMoves::start(Fighter& me, int what) {
    switch (what) {
        case act::be_struck: start_struck(me); return true;
        case act::be_struck_in_air: start_struck_in_air(me); return true;
        case act::crumple: start_crumple(me); return true;
        case act::fly_up: start_fly_up(me); return true;
        case act::fly_away: start_fly_away(me); return true;
        case act::be_slammed: start_slammed(me); return true;
        case act::hit_wall: start_hit_wall(me); return true;
        case act::lie: start_lie(me); return true;
        case act::drop_from_wall: start_drop_from_wall(me); return true;
        case act::come_to: start_come_to(me); return true;
        case act::get_up: start_get_up(me); return true;
        case act::be_beaten: start_beaten(me); return true;
        case act::lie_beaten:
            start_come_to(me);
            me.state = act::lie_beaten;
            return true;
        default: return false;
    }
}

bool StruckMoves::step(Fighter& me) {
    switch (me.state) {
        case act::be_struck: step_struck(me); return true;
        case act::be_struck_in_air: step_struck_in_air(me); return true;
        case act::crumple: begin_next_at_end(me, act::come_to); return true;
        case act::fly_up: step_fly_up(me); return true;
        case act::fly_away: step_fly_away(me); return true;
        case act::be_slammed: step_slammed(me); return true;
        case act::hit_wall:
            if (me.has(FighterMoves::struck)) moves_.be_struck_from_air(me);
            begin_next_at_end(me, act::drop_from_wall);
            return true;
        case act::lie:
            me.weight = heavy;
            if (moves_.animate(me)) return true;
            moves_.start(me, act::come_to);
            me.show(touches_down);
            moves_.animate(me);
            return true;
        case act::drop_from_wall:
            if (me.has(FighterMoves::struck))
                moves_.be_struck_from_air(me);
            else if (me.on_floor())
                moves_.start(me, act::come_to);
            moves_.animate_on(me);
            return true;
        case act::come_to: step_come_to(me); return true;
        case act::get_up: step_get_up(me); return true;
        case act::be_beaten:
            if (me.on_floor()) moves_.start(me, act::lie_beaten);
            moves_.animate_on(me);
            return true;
        case act::lie_beaten: step_lie_beaten(me); return true;
        default: return false;
    }
}

void StruckMoves::begin_next_at_end(Fighter& me, int what) {
    if (moves_.animate(me)) return;
    moves_.start(me, what);
    moves_.animate(me);
}

void StruckMoves::cry(const Fighter& me) const {
    const FighterSheet::Voices& voices = moves_.sheet(me).voices;
    if (!voices.blows.empty()) moves_.sound(voices.falls);
}

void StruckMoves::start_struck(Fighter& me) {
    constexpr int variant = 29;
    FighterMoves::take_place_of_picture(me);
    me.state = act::be_struck;
    moves_.show(me, variant);
    me.begin_animation_anew();
    me.remembered = 0;
    me.energy += energy_for_a_hit;
    me.wait_with(moves_.speeds(FighterSheets::struck));
    me.counter = me.speeds->counter;
    me.y = FighterMoves::floor_y;
}

void StruckMoves::step_struck(Fighter& me) {
    me.sprite.order = behind;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (me.counter > 0) {
        if (--me.counter != 0) return;
        me.begin(*me.speeds);
        me.counter = 0;
        return;
    }
    if (moves_.animate(me)) return;
    me.guard_wait = guard_waits;
    moves_.start(me, act::stand);
    moves_.animate(me);
}

void StruckMoves::start_struck_in_air(Fighter& me) {
    constexpr int variant = 31;
    FighterMoves::take_place_of_picture(me);
    me.in_air = true;
    me.state = act::be_struck_in_air;
    moves_.show(me, variant);
    me.begin_animation_anew();
    me.remembered = 0;
    me.energy += energy_for_a_hit;
    me.wait_with(moves_.speeds(FighterSheets::struck_in_air));
    me.counter = me.speeds->counter;
}

void StruckMoves::step_struck_in_air(Fighter& me) {
    me.sprite.order = behind;
    me.moves_by_itself = true;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
        moves_.animate_on(me);
    } else if (me.on_floor()) {
        moves_.start(me, act::be_struck);
        moves_.sound(steps_down);
        moves_.dust_on_both_sides(dust, me);
    } else if (me.counter > 0) {
        if (--me.counter == 0) {
            me.begin(*me.speeds);
            me.counter = 0;
        }
    } else if (!me.has(found::meets_blow)) {
        moves_.boxes().add_to(me, moves_.shape(me), box::reach, 0);
    }
    if (moves_.animate(me)) return;
    me.guard_wait = guard_waits;
    moves_.start(me, act::fall);
    moves_.animate(me);
}

void StruckMoves::start_crumple(Fighter& me) {
    constexpr int variant = 37;
    me.state = act::crumple;
    moves_.show(me, variant);
    me.begin(moves_.speeds(FighterSheets::still));
    moves_.camera().shake(falls_shake);
}

void StruckMoves::start_fly_up(Fighter& me) {
    constexpr int variant = 34;
    me.state = act::fly_up;
    moves_.show(me, variant);
    me.begin(moves_.sheet(me).speeds[FighterSheet::jump_high]);
    me.speed_x = me.change_x = 0;
    me.y -= moves_.shape_in_air(me).bottom * 256;
    cry(me);
}

void StruckMoves::step_fly_up(Fighter& me) {
    me.in_air = true;
    me.weight = heavy;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else if (me.speed_y > 256) {
        me.guard_wait = guard_waits;
        moves_.start(me, act::fall);
    } else if (--me.counter > 0) {
        me.speed_y -= me.change_y;
    }
    moves_.animate_on(me);
}

void StruckMoves::start_fly_away(Fighter& me) {
    constexpr int variant = 33;
    constexpr int falls_faster = 40;
    const Fighter& other = moves_.other(me);
    moves_.face_other(me);
    me.state = act::fly_away;
    moves_.show(me, variant);
    me.begin(moves_.speeds(FighterSheets::flies_away));
    if (me.looks_right == other.looks_right) me.speed_x = -me.speed_x;
    if (!me.in_air)
        me.y -= moves_.shape_in_air(me).bottom * 256;
    else if (other.in_air)
        me.change_y += falls_faster;
    me.in_air = true;
    cry(me);
}

void StruckMoves::step_fly_away(Fighter& me) {
    if (me.has(FighterMoves::struck))
        moves_.be_struck_from_air(me);
    else if (me.on_floor())
        moves_.start(me, act::come_to);
    else if ((me.touched & (touch::wall | touch::edge_of_view)) != 0)
        moves_.start(me, act::hit_wall);
    moves_.animate_on(me);
}

void StruckMoves::start_slammed(Fighter& me) {
    constexpr int variant = 35;
    me.weight = heavy;
    moves_.face_other(me);
    me.state = act::be_slammed;
    moves_.show(me, variant);
    me.begin(moves_.speeds(FighterSheets::is_slammed));
    cry(me);
}

void StruckMoves::step_slammed(Fighter& me) {
    me.weight = heavy;
    if (me.has(FighterMoves::struck))
        moves_.be_struck_from_air(me);
    else if (me.on_floor())
        moves_.start(me, act::lie);
    moves_.animate_on(me);
}

void StruckMoves::start_hit_wall(Fighter& me) {
    constexpr int variant = 38;
    constexpr int shake = 5;
    constexpr int effect = 5;
    constexpr int view_width = 240;
    me.state = act::hit_wall;
    moves_.show(me, variant);
    me.begin(moves_.speeds(FighterSheets::still));
    moves_.camera().shake(shake);
    moves_.effect(effect, me, FighterMoves::Turned::as_he, moves_.camera().place().x + (me.looks_right ? 0 : view_width), me.y >> 8);
    moves_.sound(falls_down);
}

void StruckMoves::drop(Fighter& me) {
    constexpr int crash = 6;
    constexpr int big_dust = 7;
    moves_.effect_at_feet(crash, me, FighterMoves::Turned::as_he);
    moves_.dust_on_both_sides(big_dust, me);
}

void StruckMoves::start_lie(Fighter& me) {
    constexpr int least = -30;
    me.in_air = false;
    me.weight = heavy;
    me.state = act::lie;
    moves_.show(me, lies);
    me.begin_animation_anew();
    me.begin(moves_.speeds(FighterSheets::still));
    me.counter = least;
    me.y = FighterMoves::floor_y;
    drop(me);
    moves_.camera().shake(falls_shake);
    moves_.sound(falls_down);
}

void StruckMoves::start_drop_from_wall(Fighter& me) {
    constexpr int variant = 33;
    moves_.face_other(me);
    me.state = act::drop_from_wall;
    moves_.show(me, variant);
    me.speeds = &moves_.speeds(FighterSheets::drops_from_wall);
    me.change_x = me.speeds->change_x * me.direction();
    me.change_y = me.speeds->change_y;
    me.counter = me.speeds->counter;
}

void StruckMoves::start_come_to(Fighter& me) {
    constexpr int least = -30;
    me.in_air = false;
    moves_.show(me, lies);
    me.begin(moves_.speeds(FighterSheets::still));
    me.counter = least;
    me.y = FighterMoves::floor_y;
    if (me.state != act::lie) drop(me);
    me.state = act::come_to;
    moves_.camera().shake(falls_shake);
    moves_.sound(falls_down);
}

void StruckMoves::step_come_to(Fighter& me) {
    constexpr int longest = 120;
    constexpr int least_energy = 57;
    constexpr int short_time = 11;
    if (me.counter > 0) {
        if (me.wants(order::guard) && me.energy >= least_energy) {
            moves_.start(me, act::vanish);
            me.show(0);
            me.counter = short_time;
        } else if (me.wants(order::jump | order::strike | order::up) || me.counter >= longest) {
            moves_.start(me, act::get_up);
        }
    }
    ++me.counter;
    step_lie_beaten(me);
}

void StruckMoves::step_lie_beaten(Fighter& me) {
    if (moves_.animate(me)) return;
    me.show(touches_down);
    moves_.sound(falls_down);
    moves_.animate(me);
    moves_.camera().shake(falls_shake);
}

void StruckMoves::start_get_up(Fighter& me) {
    constexpr int variant = 41;
    me.state = act::get_up;
    moves_.show(me, variant);
    me.begin(moves_.speeds(FighterSheets::still));
}

void StruckMoves::step_get_up(Fighter& me) {
    if (moves_.animate(me)) return;
    FighterMoves::take_place_of_picture(me);
    moves_.start(me, act::stand);
    moves_.animate(me);
}

void StruckMoves::start_beaten(Fighter& me) {
    constexpr int variant = 36;
    me.state = act::be_beaten;
    moves_.show(me, variant);
    me.sprite.running.number = 0xffff;
    me.sprite.time = 0;
    me.begin(moves_.speeds(FighterSheets::is_beaten));
    if (!me.in_air) me.y += me.speed_y * 2 - moves_.shape_in_air(me).bottom * 256;
    me.in_air = true;
}

}  // namespace game
