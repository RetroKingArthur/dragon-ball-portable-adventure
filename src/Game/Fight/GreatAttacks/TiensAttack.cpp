#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int flies = 8;  // the first picture of a jump
constexpr int shines_on = 21;
constexpr int heavy = 1;
constexpr int last_step = 60;  // of the light

}  // namespace

void TiensAttack::start(Fighter& me) {
    constexpr int high = 448 * 256;
    if (me.in_air && me.y < high) return start_stop(me);
    me.begin(moves_.great_speeds(FighterSheets::tien_rises));
    moves_.show(me, flies);
    me.part = rises;
    me.in_air = true;
    me.y += me.speed_y * 2 + moves_.shape_in_air(me).top * 256;
}

void TiensAttack::step(Fighter& me) {
    switch (me.part) {
        case rises: return rise(me);
        case stops: {
            constexpr int waits_variant = 20;
            constexpr int pause = 30;
            me.weight = heavy;
            if (me.has(FighterMoves::struck)) moves_.be_struck_from_air(me);
            if (moves_.animate(me)) return;
            me.begin(moves_.speeds(FighterSheets::still));
            moves_.show_special(me, waits_variant);
            me.part = waits;
            announce(me, pause);
            moves_.animate(me);
            return;
        }
        case waits: return wait(me);
        case shines: return shine(me);
        case has_hit: return shine_on(me);
        default:
            if (me.has(FighterMoves::struck)) moves_.be_struck_from_air(me);
            go_on_after(me, act::fall);
    }
}

void TiensAttack::start_stop(Fighter& me) {
    constexpr int variant = 19;
    me.begin(moves_.speeds(FighterSheets::still));
    moves_.show_special(me, variant);
    me.part = stops;
}

void TiensAttack::rise(Fighter& me) {
    constexpr int slow = 23;
    constexpr int fast = -768;
    constexpr int top = 128 * 256;
    me.weight = heavy;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else {
        me.show(me.speed_y > fast ? slow : flies);
        if (me.y < top) start_stop(me);
    }
    if (moves_.animate(me)) return;
    me.begin_animation_anew();
    moves_.show(me, flies);
    moves_.animate(me);
}

void TiensAttack::wait(Fighter& me) {
    constexpr int steps = 40;
    constexpr int shouts = 947;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else {
        keep_dark(me);
        if (++me.counter >= steps) {
            me.begin(moves_.speeds(FighterSheets::still));
            moves_.show_special(me, shines_on);
            me.part = shines;
            moves_.sound(shouts);
        }
    }
    moves_.animate_on(me);
}

void TiensAttack::light(const Fighter& me, int age) const {
    moves_.add_beam({.kind = FightBeams::light_from_above, .age = age, .angle = 0, .from = {}, .side = me.side});
}

void TiensAttack::shine(Fighter& me) {
    constexpr int reaches_floor = 12;
    constexpr int is_wide = 21;
    constexpr int half_width = 60;
    constexpr int bottom = 512;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
        light(me, last_step);
    } else if (me.counter > last_step) {
        start_end(me);
        light(me, last_step);
    } else {
        if (me.has(found::has_hit)) me.part = has_hit;
        if (me.counter >= reaches_floor) {
            const int half = half_width - std::max(is_wide - me.counter, 0) * 6;
            const auto edge = [](int value) { return static_cast<int>(static_cast<std::int16_t>(value)); };
            moves_.boxes().add(me.side, {.left = edge((me.x >> 8) - half),
                                         .top = edge(me.y >> 8),
                                         .right = edge((me.x >> 8) + half),
                                         .bottom = bottom,
                                         .meaning = box::first_grip | box::beam | box::blow,
                                         .counter = 0});
        }
        light(me, me.counter);
        ++me.counter;
    }
    if (moves_.animate(me)) return;
    me.show(shines_on);
    moves_.animate(me);
}

void TiensAttack::shine_on(Fighter& me) {
    constexpr int light_weight = -1;
    me.weight = light_weight;
    if (++me.counter >= last_step) {
        start_end(me);
        light(me, last_step);
    } else {
        light(me, me.counter);
    }
    if (moves_.animate(me)) return;
    me.show(shines_on);
    moves_.animate(me);
}

void TiensAttack::start_end(Fighter& me) {
    constexpr int variant = 22;
    me.begin(moves_.sheet(me).speeds[FighterSheet::jump]);
    me.speed_x = me.speed_y = me.change_x = me.counter = 0;
    moves_.show_special(me, variant);
    me.part = ends;
}

}  // namespace game
