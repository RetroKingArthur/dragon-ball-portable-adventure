#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

namespace game {
namespace {

constexpr int heavy = 1;
constexpr int rises_fast = 8;  // variants of the usual animation
constexpr int rises_slowly = 9;
constexpr int falls_down = 10;
constexpr int dives = 5;  // of the special one
constexpr int stands_up = 6;
constexpr int fast = -768;
constexpr int floor_pixels = FighterMoves::floor_y >> 8;

}  // namespace

void NamsAttack::start(Fighter& me) {
    constexpr int jumps_high = 201;
    me.begin(moves_.great_speeds(FighterSheets::nam_rises));
    moves_.show(me, rises_fast);
    me.part = rises;
    me.in_air = true;
    me.change_x = 0;
    moves_.sound(jumps_high);
    me.y += me.speed_y * 2 + moves_.shape_in_air(me).top * 256;
}

void NamsAttack::step(Fighter& me) {
    switch (me.part) {
        case rises: return rise(me);
        case falls: return fall(me);
        case carries: return carry(me);
        default: return bounce(me);
    }
}

void NamsAttack::animate_anew(Fighter& me) const {
    if (moves_.animate(me)) return;
    me.begin_animation_anew();
    moves_.animate(me);
}

void NamsAttack::rise(Fighter& me) {
    const auto show_by_speed = [&me] { me.show(me.speed_y > fast ? rises_slowly : rises_fast); };
    me.weight = heavy;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else {
        show_by_speed();
        if (me.speed_y > 0) {
            me.begin(moves_.great_speeds(FighterSheets::nam_falls));
            moves_.show_special(me, dives);
            me.part = falls;
        } else {
            if (--me.counter > 0) me.speed_y -= me.change_y;
            if (me.wants(order::forward))
                me.change_x = me.speeds->change_x;
            else if (me.wants(order::back))
                me.change_x = -me.speeds->change_x;
            else
                me.change_x = 0;
        }
    }
    if (moves_.animate(me)) return;
    me.begin_animation_anew();
    show_by_speed();
    moves_.animate(me);
}

void NamsAttack::fall(Fighter& me) {
    constexpr int faster = 512;
    constexpr int power = 20;
    constexpr int crash_effect = 6;
    constexpr int dust = 7;
    constexpr int shake = 4;
    constexpr int crash_sound = 208;
    me.weight = heavy;
    if (--me.counter == 0) {
        me.change_y *= 4;
        me.speed_y += faster;
    }
    if (me.has(found::has_hit)) {
        me.part = carries;
        if (me.on_floor()) me.y = FighterMoves::floor_y;
    } else if (me.on_floor()) {
        const int x = me.x >> 8;
        const int left = moves_.shape(me).left;
        moves_.effect(crash_effect, me, FighterMoves::Turned::as_he, x, floor_pixels);
        moves_.effect(dust, me, FighterMoves::Turned::left, x - left, floor_pixels);
        moves_.effect(dust, me, FighterMoves::Turned::right, x + left, floor_pixels);
        moves_.camera().shake(shake);
        moves_.sound(crash_sound);
        start_bounce(me);
        moves_.show_special(me, stands_up);
        me.y = moves_.shape_in_air(me).top * 256 + FighterMoves::floor_y - 1;
    } else {
        moves_.boxes().add_to(me, moves_.nams_box(), box::blow | box::third_grip, power);
    }
    animate_anew(me);
}

// The other one hangs below him until both reach the floor
void NamsAttack::carry(Fighter& me) {
    constexpr int behind = 7;
    constexpr int below = 35 * 256;
    Fighter& other = moves_.other(me);
    me.sprite.order = behind;
    if (me.on_floor() || me.y >= FighterMoves::floor_y) {
        crash(me);
    } else {
        other.x = me.x;
        other.y = me.y + below;
    }
    animate_anew(me);
}

void NamsAttack::crash(Fighter& me) {
    constexpr int damage = 128;
    constexpr int hard = 2;
    constexpr int shake_steps = 13;
    constexpr int pause = 60;
    constexpr int hit = 1;
    constexpr int hit_sound = 610;
    Fighter& other = moves_.other(me);
    other.guard = 0;
    other.health -= damage;
    other.shake = hard;
    other.shake_left = shake_steps;
    moves_.moment().pause = pause;
    moves_.camera().shake(hard);
    moves_.effect(hit, other, FighterMoves::Turned::as_he, me.x >> 8, floor_pixels);
    moves_.moment().flashes_white = true;
    moves_.sound(hit_sound);
    moves_.start(other, act::lie);
    start_bounce(me);
}

void NamsAttack::start_bounce(Fighter& me) {
    me.begin(moves_.great_speeds(FighterSheets::nam_bounces));
    me.part = bounces;
}

void NamsAttack::bounce(Fighter& me) {
    if (me.sprite.animation.variant == dives) {
        moves_.show_special(me, stands_up);
        me.y = moves_.shape_in_air(me).top * 256 + FighterMoves::floor_y - 1;
        me.begin(moves_.great_speeds(FighterSheets::nam_bounces));
    } else if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else if (me.on_floor()) {
        moves_.land(me);
    }
    if (moves_.animate(me)) return;
    moves_.show(me, falls_down);
    moves_.animate(me);
}

}  // namespace game
