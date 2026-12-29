#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

namespace game {
namespace {

constexpr int jumps_off = 200;
constexpr int jumps_high = 201;
constexpr int steps_down = 203;
constexpr int view_width = 240;
constexpr int view_height = 160;

}  // namespace

bool AirMoves::start(Fighter& me, int what) {
    constexpr int jump_dust = 10;
    constexpr int high_dust = 11;
    constexpr int crouches = 7;
    constexpr int crouches_low = 12;
    const int direction = me.wants(order::forward) ? 1 : me.wants(order::back) ? -1 : 0;
    switch (what) {
        case act::crouch:
        case act::crouch_low:
            me.state = what;
            moves_.show(me, what == act::crouch ? crouches : crouches_low);
            return true;
        case act::jump: start_jump(me, {act::jump, 8, FighterSheet::jump, jumps_off, jump_dust}, direction); return true;
        case act::jump_high: start_jump(me, {act::jump_high, 13, FighterSheet::jump_high, jumps_high, high_dust}, direction); return true;
        case act::jump_far: start_jump(me, {act::jump_far, 17, FighterSheet::jump_far, jumps_off, jump_dust}, me.wants(order::up | order::down) ? 0 : me.wants(order::back) ? -1 : 1); return true;
        case act::fall: start_fall(me); return true;
        case act::jump_again: start_jump_again(me); return true;
        case act::cling: start_cling(me); return true;
        case act::hover: start_hover(me); return true;
        default: return false;
    }
}

bool AirMoves::step(Fighter& me) {
    switch (me.state) {
        case act::crouch: step_crouch(me); return true;
        case act::crouch_low: step_crouch_low(me); return true;
        case act::jump:
        case act::jump_high:
        case act::jump_far: step_jump(me); return true;
        case act::jump_again: step_jump_again(me); return true;
        case act::cling: step_cling(me); return true;
        case act::leave_wall: step_leave_wall(me); return true;
        case act::hover: step_hover(me); return true;
        default: return false;
    }
}

void AirMoves::start_jump(Fighter& me, const Jump& jump, int direction) {
    me.in_air = true;
    me.state = jump.state;
    moves_.show(me, jump.variant);
    me.begin(moves_.sheet(me).speeds[jump.way]);
    me.speed_x *= direction;
    me.change_x *= direction;
    moves_.sound(jump.sound);
    moves_.effect_at_feet(jump.effect, me, FighterMoves::Turned::as_he);
    me.y += me.speed_y * 2 - moves_.shape_in_air(me).bottom * 256;
}

// If the other one is high above, he jumps after him
void AirMoves::start_after_crouch(Fighter& me, int what) {
    constexpr int high = 200;
    const Fighter& other = moves_.other(me);
    if (other.state == act::fly_up || other.y >> 8 < high) {
        moves_.start(me, act::jump_high);
    } else {
        moves_.start(me, what);
        if (what == act::jump_high) me.counter = 0;
    }
}

void AirMoves::start_fall(Fighter& me) {
    me.state = act::jump;
    moves_.show(me, FighterMoves::variant_in_air(me));
    me.speeds = &moves_.sheet(me).speeds[FighterSheet::jump_high];
    FighterMoves::clear_row(me);
    if (me.change_y != 0) return;
    me.is_hovering = false;
    me.change_y = me.speeds->change_y;
}

void AirMoves::start_jump_again(Fighter& me) {
    constexpr int variant = 28;
    me.jumped_again = true;
    me.state = act::jump_again;
    moves_.show(me, variant);
    me.begin(moves_.sheet(me).speeds[FighterSheet::hover]);
    const int direction = me.wants(order::forward) ? 1 : me.wants(order::back) ? -1 : 0;
    me.speed_x *= direction;
    me.change_x *= direction;
}

void AirMoves::start_cling(Fighter& me) {
    constexpr int variant = 21;
    constexpr int steps = 3;
    constexpr int dust = 14;
    const FightCamera::Place view = moves_.camera().place();
    me.begin(moves_.speeds(FighterSheets::still));
    moves_.show(me, variant);
    me.in_air = true;
    me.state = act::cling;
    me.counter = steps;
    me.screen_x = (me.x >> 8) - view.x;
    me.screen_y = (me.y >> 8) - view.y;
    FighterMoves::clear_row(me);
    moves_.sound(steps_down);
    const bool left = me.screen_x < view_width / 2;
    moves_.effect(dust, me, left ? FighterMoves::Turned::right : FighterMoves::Turned::left, view.x + (left ? 0 : view_width), me.y >> 8);
    me.turn(!left);
    me.climbs_up = me.wants(order::up);
    me.drops_down = false;
}

void AirMoves::start_leave_wall(Fighter& me, From from) {
    constexpr int up_variant = 19;
    constexpr int variant = 8;
    moves_.face_other(me);
    me.begin(moves_.speeds(from == From::up ? FighterSheets::climbs_wall : from == From::ahead ? FighterSheets::leaves_wall : FighterSheets::drops));
    moves_.show_special(me, from == From::up ? up_variant : variant);
    me.in_air = true;
    me.state = act::leave_wall;
    moves_.sound(jumps_off);
}

void AirMoves::start_hover(Fighter& me) {
    constexpr int wind = 8;
    me.is_hovering = true;
    me.state = act::hover;
    me.begin(moves_.sheet(me).speeds[FighterSheet::hover]);
    moves_.effect(wind, me, FighterMoves::Turned::right, me.x >> 8, (me.y >> 8) + moves_.shape_in_air(me).bottom);
    moves_.show(me, 0);
    steer_hovering(me);
}

void AirMoves::step_crouch(Fighter& me) {
    if (me.has(FighterMoves::struck)) moves_.be_struck(me);
    if (moves_.animate(me)) return;
    start_after_crouch(me, act::jump);
    moves_.animate(me);
}

void AirMoves::step_crouch_low(Fighter& me) {
    moves_.face_other(me);
    if (me.has(FighterMoves::struck)) moves_.be_struck(me);
    if (moves_.animate(me)) return;
    start_after_crouch(me, act::jump_high);
    moves_.animate(me);
}

void AirMoves::step_jump(Fighter& me) {
    moves_.face_other_in_air(me);
    FighterMoves::clear_row(me);
    if (me.wants(order::strike)) me.remembered = me.orders;
    if (me.has(FighterMoves::struck))
        moves_.be_struck_from_air(me);
    else if (me.on_floor())
        moves_.land(me);
    else if (!act_in_air(me))
        rise(me);
    moves_.animate_on(me);
}

bool AirMoves::act_in_air(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    if (me.wants(order::strike)) {
        moves_.start(me, act::strike_in_air);
        return true;
    }
    if (moves_.do_special(me)) return true;
    if (me.counter != 0 || !me.wants(order::jump)) return false;
    const int y = me.y >> 8;
    const int top = moves_.camera().goal().y;
    if (sheet.jumps_again && !me.jumped_again)
        moves_.start(me, act::jump_again);
    else if (sheet.climbs && (me.touched & touch::near_edge_of_view) != 0)
        moves_.start(me, act::cling);
    else if (sheet.hovers && y > top && y < top + view_height && !me.jumped_again)
        moves_.start(me, act::hover);
    else
        return false;
    return true;
}

// He rises as long as he is not above the other one
void AirMoves::rise(Fighter& me) {
    if (me.counter > 0) {
        --me.counter;
        if (me.counter > 0) {
            if ((me.y - moves_.other(me).y) >> 8 < 0)
                me.counter = 0;
            else
                me.speed_y -= me.change_y;
        }
    } else {
        me.counter = 0;
    }
    FighterMoves::steer(me);
    me.show(FighterMoves::variant_in_air(me));
}

void AirMoves::step_jump_again(Fighter& me) {
    moves_.face_other_in_air(me);
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else if (me.on_floor()) {
        moves_.land(me);
    } else {
        FighterMoves::steer(me);
        // Below zero: he has asked for one more
        if (me.counter > 0) {
            if (--me.counter == 0)
                moves_.start(me, act::fall);
            else if (me.wants(order::jump))
                me.counter = -me.counter;
        } else if (me.counter < 0 && ++me.counter == 0) {
            moves_.start(me, act::jump_again);
        }
    }
    moves_.animate_on(me);
}

void AirMoves::step_cling(Fighter& me) {
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else {
        if (me.wants(order::up | order::down | order::forward | order::back)) {
            me.climbs_up = me.wants(order::up);
            me.drops_down = !me.climbs_up && me.wants(order::down);
        }
        if (--me.counter <= 0) start_leave_wall(me, me.climbs_up ? From::up : me.drops_down ? From::down : From::ahead);
    }
    if (moves_.animate(me)) return;
    constexpr int clings = 21;
    me.show(clings);
    me.begin_animation_anew();
    moves_.animate(me);
}

// Also a blow, as long as he flies
void AirMoves::step_leave_wall(Fighter& me) {
    constexpr int flies = 8;
    const auto take_remembered = [&me] {
        if (me.remembered == 0) return false;
        me.orders = me.remembered;
        me.remembered = 0;
        return true;
    };
    moves_.face_other_in_air(me);
    if (me.wants(order::strike)) me.remembered = me.orders;
    if (me.has(found::is_hit)) {
        moves_.be_struck_from_air(me);
        me.is_hovering = false;
    } else if (me.on_floor()) {
        moves_.land(me);
        me.is_hovering = false;
    } else if (me.has(found::guard_was_hit)) {
        moves_.start(me, act::hold_out_in_air);
        me.is_hovering = false;
    } else if (me.has(found::blow_is_over)) {
        take_remembered();
        moves_.start(me, act::fail_in_air);
    } else if (me.has(found::breaks_guard | found::has_hit | found::blow_was_weaker)) {
        if (take_remembered()) {
            moves_.start(me, act::strike_in_air);
        } else {
            FighterMoves::take_place_of_picture(me);
            moves_.start(me, act::end_blow_in_air);
        }
    } else {
        FighterMoves::steer(me);
        me.attacks = true;
    }
    if (moves_.animate(me)) return;
    moves_.show_special(me, flies);
    moves_.animate(me);
}

void AirMoves::steer_hovering(Fighter& me) {
    constexpr int stays = 22;
    constexpr int up = 23;
    constexpr int forward = 24;
    constexpr int back = 25;
    constexpr int down = 26;
    const auto way = [&me](std::uint32_t plus, std::uint32_t minus) { return me.wants(plus) ? 1 : me.wants(minus) ? -1 : 0; };
    const int x = way(order::forward, order::back);
    const int y = -way(order::up, order::down);
    me.show(y < 0 ? up : y > 0 ? down : x > 0 ? forward : x < 0 ? back : stays);
    me.speed_x = me.speeds->x * x;
    me.speed_y = me.speeds->y * y;
}

void AirMoves::step_hover(Fighter& me) {
    constexpr int lands = 27;
    constexpr int light = -2;  // the camera follows the other one
    me.weight = light;
    moves_.face_other(me);
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
        me.is_hovering = false;
    } else if (me.on_floor()) {
        moves_.land(me);
        me.show(lands);
        me.is_hovering = false;
    } else if (me.wants(order::jump)) {
        moves_.start(me, act::fall);
        me.change_y = me.speeds->change_y;
        me.is_hovering = false;
    } else if (!moves_.do_special(me, true)) {
        if (me.wants(order::strike)) {
            me.speed_x = me.speed_y = 0;
            moves_.start(me, act::strike_in_air);
        } else {
            steer_hovering(me);
        }
    }
    if (moves_.animate(me)) return;
    me.begin_animation_anew();
    moves_.animate(me);
}

}  // namespace game
