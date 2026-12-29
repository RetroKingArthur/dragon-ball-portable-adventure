#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

namespace game {
namespace {

constexpr int heavy = 1;
constexpr int hard_hit = 205;
constexpr int hard_shake = 2;
constexpr int is_held = 38;
constexpr int touches_down = 40;

}  // namespace

bool GrippedMoves::start(Fighter& me, int what) {
    constexpr int falls_back = 36;
    switch (what) {
        case act::be_gripped: start_gripped(me); return true;
        case act::be_dashed_down: start_dashed_down(me); return true;
        case act::be_held: start_held(me); return true;
        case act::be_drained:
            me.state = what;
            moves_.show(me, is_held);
            me.counter = 0;
            me.in_air = true;
            me.shake = hard_shake;
            me.shake_left = 0;
            return true;
        case act::be_caught:
            moves_.face_other(me);
            me.state = what;
            moves_.show(me, falls_back);
            me.begin(moves_.speeds(FighterSheets::still));
            return true;
        default: return false;
    }
}

bool GrippedMoves::step(Fighter& me) {
    switch (me.state) {
        case act::be_gripped: step_gripped(me); return true;
        case act::be_dashed_down: step_dashed_down(me); return true;
        case act::be_held: step_held(me); return true;
        case act::be_drained: step_drained(me); return true;
        case act::be_caught: step_caught(me); return true;
        default: return false;
    }
}

void GrippedMoves::animate_anew(Fighter& me) const {
    if (moves_.animate(me)) return;
    me.begin_animation_anew();
    moves_.animate(me);
}

void GrippedMoves::show_glow(const Fighter& me) const {
    constexpr int glow = 57;
    moves_.show_lasting(glow, me, me.x >> 8, me.y >> 8);
}

void GrippedMoves::show_behind(Fighter& me) {
    me.sprite.order = 5;
    me.sprite.priority = 1;
}

void GrippedMoves::start_gripped(Fighter& me) {
    constexpr int variant = 35;
    me.in_air = true;
    me.weight = heavy;
    moves_.face_other(me);
    me.state = act::be_gripped;
    moves_.show(me, variant);
    me.guard = 0;
    me.begin(moves_.speeds(FighterSheets::is_gripped));
}

void GrippedMoves::step_gripped(Fighter& me) {
    constexpr int pause = 30;
    me.weight = heavy;
    if (me.on_floor()) {
        moves_.start(me, moves_.time_is_over() ? act::come_to : act::be_dashed_down);
        moves_.moment().pause = pause;
    }
    animate_anew(me);
}

void GrippedMoves::start_dashed_down(Fighter& me) {
    constexpr int damage = 20;
    constexpr int pause = 6;
    constexpr int hit = 1;
    constexpr int steps = 4;
    moves_.start(me, act::lie);
    me.state = act::be_dashed_down;
    me.weight = heavy;
    me.health -= damage;
    ++moves_.moment().hits[static_cast<std::size_t>(1 - me.side)];
    moves_.moment().pause = pause;
    moves_.effect_at_feet(hit, me, FighterMoves::Turned::as_he);
    moves_.camera().shake(hard_shake);
    moves_.sound(hard_hit);
    me.counter = steps;
}

void GrippedMoves::lie_still(Fighter& me) {
    moves_.start(me, act::come_to);
    me.show(touches_down);
    moves_.animate(me);
}

void GrippedMoves::step_dashed_down(Fighter& me) {
    const Fighter& other = moves_.other(me);
    me.weight = heavy;
    if (moves_.time_is_over())
        lie_still(me);
    else if (--me.counter <= 0 && other.state == act::do_great_attack && other.counter != 0)
        moves_.start(me, act::be_dashed_down);  // the beam still presses on him
    if (!moves_.animate(me)) lie_still(me);
}

void GrippedMoves::start_held(Fighter& me) {
    me.state = act::be_held;
    me.begin(moves_.speeds(FighterSheets::still));
    moves_.show(me, is_held);
    moves_.camera().shake(hard_shake);
    moves_.sound(hard_hit);
    if (!me.in_air) me.y -= moves_.shape_in_air(me).bottom * 256;
    me.in_air = true;
    me.guard = 0;
}

// Floats to a place before the other one
void GrippedMoves::step_held(Fighter& me) {
    constexpr int distance = 100;
    constexpr int nearest = 75;
    constexpr int farthest = 85;
    constexpr int height = 107656;  // in the end, in 1/256 pixels
    constexpr int middle = 256;
    Fighter& other = moves_.other(me);
    const int x = other.x >> 8;
    const int direction = other.direction();
    me.begin(moves_.speeds(FighterSheets::still));
    show_behind(me);
    if ((me.touched & touch::wall) != 0) other.x += me.x >> 8 > middle ? -1024 : 1024;
    const int away = (x - (me.x >> 8)) * direction;
    if (away < nearest || away > farthest) me.x = (me.x * 7 + (x + distance * direction) * 256) >> 3;
    me.y = (me.y * 7 + height) >> 3;
    if ((moves_.moment().steps & 2) != 0) show_glow(me);
    animate_anew(me);
}

void GrippedMoves::step_drained(Fighter& me) {
    show_behind(me);
    me.guard = 0;
    --me.health;
    // He can shorten it by pressing buttons
    if (me.wants(order::jump | order::strike | order::up | order::down | order::forward | order::back)) {
        ++moves_.other(me).age;
    } else {
        ++me.counter;
        me.shake_left = me.counter & 15;
    }
    show_glow(me);
    animate_anew(me);
}

void GrippedMoves::step_caught(Fighter& me) {
    me.has_no_body = true;
    const int part = moves_.other(me).part;
    if (part != 1 && part != 2) moves_.start(me, act::lie);
    animate_anew(me);
}

}  // namespace game
