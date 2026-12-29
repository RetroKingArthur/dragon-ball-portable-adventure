#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"

namespace game {

void PiccolosAttack::start(Fighter& me) {
    constexpr int variant = 19;
    constexpr int steps = 50;
    me.speed_x = me.speed_y = 0;
    me.speeds = &moves_.speeds(FighterSheets::still);
    me.part = gathers;
    moves_.show_special(me, variant);
    me.counter = steps;
}

void PiccolosAttack::step(Fighter& me) {
    switch (me.part) {
        case gathers: return gather(me);
        case waits: return wait(me);
        case fires: return fire(me);
        default:
            if (me.has(FighterMoves::struck)) moves_.be_struck(me);
            go_on_after(me, act::stand);
    }
}

void PiccolosAttack::gather(Fighter& me) {
    constexpr int gathers_more = 20;
    constexpr int waits_variant = 21;
    constexpr int pause = 45;
    constexpr int hum = 335;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (--me.counter <= 0) {
        moves_.show_special(me, waits_variant);
        me.part = waits;
        announce(me, pause);
        me.age = -1;
    }
    if (moves_.moment().steps % 16 == 0) moves_.sound(hum);
    if (moves_.animate(me)) return;
    moves_.show_special(me, gathers_more);
    moves_.animate(me);
}

// Below zero: the animation is not over yet
void PiccolosAttack::wait(Fighter& me) {
    constexpr int variant = 22;
    constexpr int shouts = 965;
    constexpr int fires_sound = 342;
    constexpr int first_step = 20;
    keep_dark(me);
    if (me.has(FighterMoves::struck)) moves_.be_struck(me);
    if (me.age < 0) {
        if (moves_.animate(me)) return;
        me.age = 0;
        moves_.animate(me);
    } else if (!moves_.moment().stands_still) {
        me.part = fires;
        me.begin(moves_.speeds(FighterSheets::still));
        me.angle = me.looks_right ? 0 : engine::full_turn / 2;
        moves_.show_special(me, variant);
        moves_.sound(shouts);
        moves_.sound(fires_sound);
        me.age = first_step;
    }
}

void PiccolosAttack::fire(Fighter& me) {
    constexpr int fires_on = 22;
    constexpr int ends_variant = 23;
    constexpr int beam = 22;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else {
        const FightBeams::Beam mine{.kind = beam, .age = me.age, .angle = me.angle, .from = {20 * me.direction(), -36}, .side = me.side};
        const bool has_room = moves_.has_room_for_beam();
        const bool is_over = moves_.add_beam(mine);
        if (has_room) moves_.hit_with(me, hit_of_piccolos_beam(mine, moves_.sight().fighter(me.side), moves_.sight().fighter(1 - me.side)));
        if (is_over) {
            me.part = ends;
            me.age = 0;
            moves_.show_special(me, ends_variant);
        }
        ++me.age;
    }
    if (moves_.animate(me)) return;
    me.begin_animation_anew();
    moves_.show_special(me, fires_on);
    moves_.animate(me);
}

}  // namespace game
