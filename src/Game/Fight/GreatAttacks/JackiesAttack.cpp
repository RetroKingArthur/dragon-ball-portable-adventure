#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {

constexpr int gathers_more = 20;  // variants
constexpr int raises_hands = 21;
constexpr int glow_of_gathering = 54;  // effects
constexpr int glow_of_hands = 55;
constexpr int lightning_glow = 56;
constexpr int lightning = 340;  // a sound

constexpr int lightning_reaches = 18;  // beams
constexpr int lightning_holds = 19;
constexpr int lightning_ends = 20;

}  // namespace

void JackiesAttack::start(Fighter& me) {
    constexpr int variant = 19;
    constexpr int steps = 19;
    me.speed_x = me.speed_y = 0;
    me.speeds = &moves_.speeds(FighterSheets::still);
    moves_.show_special(me, variant);
    me.part = gathers;
    me.counter = steps;
}

void JackiesAttack::step(Fighter& me) {
    switch (me.part) {
        case gathers: return gather(me);
        case waits: return wait(me);
        case reaches: return reach(me);
        case holds: return hold(me);
        case drains: return drain(me);
        default: break;
    }
    if (me.has(FighterMoves::struck))
        moves_.be_struck(me);
    else if (me.part == ends)
        lighten(me, lightning_ends, me.counter++);
    go_on_after(me, act::stand);
}

void JackiesAttack::gather(Fighter& me) {
    constexpr int steps = 25;
    constexpr int pause = 30;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else {
        if (me.sprite.animation.variant == gathers_more) show_glow(glow_of_gathering, me);
        if (--me.counter <= 0) {
            moves_.show_special(me, gathers_more);
            me.part = waits;
            me.counter = steps;
            me.age = 0;
            announce(me, pause);
        }
    }
    if (moves_.animate(me)) return;
    moves_.show_special(me, gathers_more);
    moves_.animate(me);
}

void JackiesAttack::wait(Fighter& me) {
    constexpr int steps = 16;
    constexpr int fires = 22;
    constexpr int shouts = 930;
    keep_dark(me);
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else {
        if (--me.counter <= 0) {
            moves_.show_special(me, raises_hands);
            me.counter = steps;
        }
        if (me.sprite.animation.variant == raises_hands) show_glow(glow_of_hands, me);
        if (me.sprite.animation.variant == gathers_more) show_glow(glow_of_gathering, me);
    }
    if (moves_.animate(me)) return;
    // A little upwards
    constexpr int half = engine::full_turn / 2;
    constexpr int up = 96;
    moves_.show_special(me, fires);
    me.part = reaches;
    me.counter = 0;
    me.angle = me.looks_right ? 2 * half - up : half + up;
    moves_.sound(shouts);
    moves_.animate(me);
}

void JackiesAttack::reach(Fighter& me) {
    constexpr int steps_of_holding = 45;
    constexpr int a_step = 8;  // pixels
    constexpr int spark = 12;
    constexpr int dust = 13;
    const int steps = moves_.moment().steps;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else if (lighten(me, lightning_reaches, me.age)) {
        start_end(me, misses);
    } else if (me.has(found::has_hit)) {
        me.part = holds;
        me.counter = steps_of_holding;
        show_glow(lightning_glow, me);
    } else {
        if (steps % 16 == 0) moves_.sound(lightning);
        show_glow(lightning_glow, me);
        const auto wave = engine::sine_wave();
        const int distance = std::abs(moves_.other(me).x - me.x) >> 8;
        const bool is_short = distance > me.age * a_step;
        const int length = std::min(distance, me.age * a_step);
        const int x = ((me.x + length * (wave[static_cast<std::size_t>(me.angle + engine::full_turn / 4)] >> 6)) >> 8) + hand(me).x;
        const int y = (me.y + length * (wave[static_cast<std::size_t>(me.angle)] >> 6)) >> 8;
        const auto edge = [](int value) { return static_cast<int>(static_cast<std::int16_t>(value)); };
        moves_.boxes().add(me.side, {.left = edge(is_short ? x : x - 16),
                                     .top = edge(y - 28),
                                     .right = edge(is_short ? x + 32 : x + 16),
                                     .bottom = edge(y + 4),
                                     .meaning = box::second_grip | box::beam | box::blow,
                                     .counter = 1});
        me.power = 1;
        if (steps % 32 == 0) {
            const int behind = moves_.shape(me).left * me.direction();
            moves_.effect_at_feet(dust, me, FighterMoves::Turned::as_he, behind);
            moves_.effect_at_feet(spark, me, FighterMoves::Turned::as_he, behind);
        }
        ++me.age;
    }
    moves_.animate_on(me);
}

void JackiesAttack::hold(Fighter& me) {
    constexpr int most_steps = 240;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else {
        ++me.age;
        lighten(me, lightning_holds, me.age >> 1);
        if (moves_.moment().steps % 16 == 0) moves_.sound(lightning);
        show_glow(lightning_glow, me);
        if (--me.counter <= 0) {
            me.part = drains;
            me.counter = most_steps;
            moves_.start(moves_.other(me), act::be_drained);
        }
    }
    moves_.animate_on(me);
}

// Both press buttons: he to make it last, the other one to get free
void JackiesAttack::drain(Fighter& me) {
    constexpr int drains_sound = 210;
    constexpr int longest = 240;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck(me);
    } else {
        if (moves_.moment().steps % 32 == 0) moves_.sound(drains_sound);
        me.age += 2;
        lighten(me, lightning_holds, me.age);
        show_glow(lightning_glow, me);
        if (me.wants(order::jump | order::strike | order::up | order::down | order::forward | order::back)) --me.age;
        --me.counter;
        if (me.counter <= 0 || me.age >> 1 > longest) {
            start_end(me, ends);
            moves_.start(moves_.other(me), act::drop_from_wall);
        }
    }
    moves_.animate_on(me);
}

void JackiesAttack::start_end(Fighter& me, Part part) {
    constexpr int variant = 23;
    moves_.show_special(me, variant);
    me.part = part;
    me.counter = 0;
}

}  // namespace game
