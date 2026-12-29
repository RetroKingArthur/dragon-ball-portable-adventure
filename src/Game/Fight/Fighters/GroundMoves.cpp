#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

namespace game {
namespace {

constexpr int stands = 0;
constexpr int brakes = 6;
constexpr int guards = 42;
constexpr int wins = 45;

constexpr int jumps_off = 200;
constexpr int dashes = 202;
constexpr int steps_down = 203;
constexpr int dust = 13;
constexpr int dust_ahead = 14;

}  // namespace

bool GroundMoves::start(Fighter& me, int what) {
    const FighterSheet& sheet = moves_.sheet(me);
    switch (what) {
        case act::stand: start_stand(me); return true;
        case act::walk_forward:
        case act::walk_back:
            me.state = what;
            moves_.show(me, what);
            me.begin(sheet.speeds[what == act::walk_forward ? FighterSheet::walk_forward : FighterSheet::walk_back]);
            return true;
        case act::dash_forward: start_dash(me, true); return true;
        case act::dash_back: start_dash(me, false); return true;
        case act::brake: start_brake(me); return true;
        case act::guard: start_guard(me); return true;
        default: return false;
    }
}

bool GroundMoves::step(Fighter& me) {
    switch (me.state) {
        case act::stand: step_stand(me); return true;
        case act::walk_forward: step_walk_forward(me); return true;
        case act::walk_back: step_walk_back(me); return true;
        case act::dash_forward: step_dash_forward(me); return true;
        case act::dash_back: step_dash_back(me); return true;
        case act::brake: step_brake(me); return true;
        case act::guard: step_guard(me); return true;
        case act::pose: step_pose(me); return true;
        case act::wait: moves_.face_other(me); return true;
        default: return false;
    }
}

void GroundMoves::start_stand(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    me.in_air = false;
    me.state = act::stand;
    if (sheet.charges && me.energy >= FighterMoves::one_level && me.wants(order::charge))
        moves_.show_special(me, sheet.charge.goes_on);
    else
        moves_.show(me, stands);
    me.y = FighterMoves::floor_y;
    me.jumped_again = false;
    me.speed_x = me.speed_y = me.counter = 0;  // what changes the speeds stays
    me.speeds = &moves_.speeds(FighterSheets::still);
    if (me.row_left == 0) FighterMoves::clear_row(me);
    me.remembered = 0;
    if (me.wants(order::back)) moves_.start(me, act::walk_back);
}

void GroundMoves::start_dash(Fighter& me, bool forward) {
    constexpr int variant_forward = 3;
    constexpr int variant_back = 5;
    const FighterSheet& sheet = moves_.sheet(me);
    me.state = forward ? act::dash_forward : act::dash_back;
    moves_.show(me, forward ? variant_forward : variant_back);
    me.begin(sheet.speeds[forward ? FighterSheet::dash_forward : FighterSheet::dash_back]);
    moves_.sound(dashes);
    const int behind = moves_.shape(me).left * me.direction();
    moves_.effect_at_feet(dust, me, forward ? FighterMoves::Turned::as_he : FighterMoves::Turned::against_him, forward ? behind : -behind);
}

void GroundMoves::start_brake(Fighter& me) {
    moves_.start(me, act::stand);
    me.state = act::brake;
    moves_.show(me, brakes);
    moves_.sound(jumps_off);
    moves_.dust_on_both_sides(dust, me);
}

void GroundMoves::start_guard(Fighter& me) {
    me.state = act::guard;
    moves_.show(me, guards);
    me.wait_with(moves_.speeds(FighterSheets::guards));
}

bool GroundMoves::obey(Fighter& me) {
    if (me.wants(order::jump_after_up) && me.state != act::walk_back) {
        moves_.start(me, act::crouch_low);
    } else if (me.wants(order::dash_forward)) {
        if (me.wants(order::jump)) {
            moves_.start(me, act::jump_far);
        } else {
            const bool storms = me.wants(order::strike) && moves_.sheet(me).storms;
            moves_.start(me, act::dash_forward);
            if (storms) moves_.start(me, act::storm);
        }
    } else if (me.wants(order::dash_back)) {
        moves_.start(me, act::dash_back);
    } else if (me.wants(order::jump)) {
        moves_.start(me, act::crouch);
    } else if (me.wants(order::strike)) {
        moves_.start(me, act::strike);
        me.begin(moves_.speeds(FighterSheets::still));
    } else {
        return false;
    }
    return true;
}

void GroundMoves::go_back(Fighter& me) { moves_.start(me, moves_.other(me).attacks ? act::guard : act::walk_back); }

void GroundMoves::step_stand(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    moves_.face_other(me);
    me.orders |= me.remembered;
    me.remembered = 0;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (me.orders != 0 && !obey(me)) {
        if (me.wants(order::forward))
            moves_.start(me, act::walk_forward);
        else if (me.wants(order::back))
            go_back(me);
        else if (!moves_.do_special(me))
            charge(me);
    }
    if (moves_.animate(me)) return;
    if (sheet.charges && me.wants(order::charge))
        moves_.show_special(me, sheet.charge.goes_on);
    else
        moves_.show(me, stands);
    moves_.animate(me);
}

void GroundMoves::charge(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    const bool has_energy = me.energy >= FighterMoves::one_level;
    const int level = me.charge / FighterMoves::one_level;
    if (sheet.charges && has_energy && me.wants(order::begin_charge))
        moves_.show_special(me, sheet.charge.begins);
    else if (!me.wants(order::charge) || !has_energy)
        moves_.show(me, stands);
    else if (me.sprite.animation.variant == sheet.charge.goes_on && sheet.charge.effect != -1 && level > 0)
        moves_.show_lasting(sheet.charge.effect + level - 1, me, (me.x >> 8) + sheet.charge.x * me.direction(), (me.y >> 8) + sheet.charge.y);
}

void GroundMoves::step_walk_forward(Fighter& me) {
    moves_.face_other(me);
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (!obey(me)) {
        if (me.wants(order::back))
            go_back(me);
        else if (!moves_.do_special(me) && !me.wants(order::forward))
            moves_.start(me, act::stand);
    }
    if (moves_.animate(me)) return;
    me.sprite.time = 0;
    moves_.animate(me);
}

void GroundMoves::step_walk_back(Fighter& me) {
    moves_.face_other(me);
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (me.has(found::guards)) {
        const int counter = me.counter;
        moves_.start(me, act::guard);
        me.begin(*me.speeds);
        me.counter = counter;
    } else if (!obey(me)) {
        if (me.wants(order::forward))
            moves_.start(me, act::walk_forward);
        else if (moves_.other(me).attacks)
            moves_.start(me, act::guard);
        else if (!moves_.do_special(me) && !me.wants(order::back))
            moves_.start(me, act::stand);
    }
    if (moves_.animate(me)) return;
    moves_.show(me, act::walk_back);
    moves_.animate(me);
}

void GroundMoves::step_dash_forward(Fighter& me) {
    constexpr int ends = 4;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (me.wants(order::jump_after_up)) {
        moves_.start(me, act::crouch_low);
    } else if (me.wants(order::jump)) {
        moves_.start(me, act::jump_far);
    } else if (me.wants(order::strike)) {
        moves_.start(me, moves_.sheet(me).storms ? act::storm : act::strike);
    } else if (--me.counter == 0) {
        moves_.start(me, act::stand);
        moves_.show(me, ends);
        moves_.sound(steps_down);
        moves_.effect_at_feet(dust_ahead, me, FighterMoves::Turned::as_he, -moves_.shape(me).left * me.direction());
    }
    moves_.animate_on(me);
}

void GroundMoves::step_dash_back(Fighter& me) {
    if (me.has(FighterMoves::struck))
        moves_.be_struck(me);
    else if (--me.counter == 0)
        moves_.start(me, act::brake);
    moves_.animate_on(me);
}

void GroundMoves::step_brake(Fighter& me) {
    if (me.has(FighterMoves::struck)) moves_.be_struck(me);
    if (moves_.animate(me)) return;
    moves_.start(me, act::stand);
    moves_.animate(me);
}

void GroundMoves::step_guard(Fighter& me) {
    if (me.has(found::is_hit))
        moves_.be_struck(me);
    else if (me.speed_x != 0)
        moves_.boxes().add_to(me, moves_.shape(me), box::guard, 0);
    else if (me.has(found::guards)) {
        me.begin(*me.speeds);
        me.counter = 0;
    } else {
        guard(me);
    }
    if (moves_.animate(me)) return;
    moves_.show(me, guards);
    moves_.animate(me);
}

void GroundMoves::guard(Fighter& me) {
    constexpr int ends = 43;
    constexpr int least_energy = 57;
    if (me.wants(order::guard) && me.energy >= least_energy) {
        moves_.start(me, act::vanish);
    } else if (me.wants(order::dash_back)) {
        moves_.start(me, act::dash_back);
    } else if (me.wants(order::jump)) {
        moves_.start(me, act::crouch);
    } else if (me.wants(order::strike)) {
        moves_.start(me, act::strike);
        me.begin(moves_.speeds(FighterSheets::still));
    } else if (!me.wants(order::back)) {
        moves_.start(me, act::stand);
        moves_.show(me, ends);
    } else {
        moves_.boxes().add_to(me, moves_.shape(me), box::guard, 0);
        ++me.counter;
    }
}

void GroundMoves::step_pose(Fighter& me) {
    const FighterSheet::Voices& voices = moves_.sheet(me).voices;
    moves_.face_other(me);
    if (me.counter++ == voices.wins_after && me.sprite.animation.variant == wins && !voices.blows.empty()) moves_.sound(voices.wins);
    if (moves_.animate(me)) return;
    moves_.start(me, act::stand);
    moves_.animate(me);
    me.is_busy = false;
}

}  // namespace game
