#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"

#include <cstdlib>

namespace game {
namespace {

constexpr int eighth = engine::full_turn / 8;
constexpr int quarter = engine::full_turn / 4;
constexpr int half = engine::full_turn / 2;
constexpr int flies = 22;
constexpr int nowhere = -1;

// The angle without a table: within each eighth of a turn it follows the slope
int rough_angle(int x, int y) {
    if (x == 0 && y == 0) return nowhere;
    const bool up = y <= 0;
    const bool left = x <= 0;
    const int wide = std::abs(x);
    const int high = std::abs(y);
    const bool steep = high >= wide;
    const int slope = steep ? wide * eighth / high : high * eighth / wide;
    // The slope counts from the nearest straight way, forwards or backwards
    const int straight = steep ? (up ? 3 * quarter : quarter) : (left ? half : up ? engine::full_turn : 0);
    const bool forwards = steep ? up != left : up == left;
    return (straight + (forwards ? slope : -slope)) % engine::full_turn;
}

}  // namespace

void GokusAttack::start(Fighter& me) {
    constexpr int variant = 19;
    constexpr int steps = 15;
    moves_.show_special(me, variant);
    me.part = gathers;
    me.counter = steps;
}

void GokusAttack::step(Fighter& me) {
    switch (me.part) {
        case gathers: return gather(me);
        case waits: return wait(me);
        default: return dive(me);
    }
}

void GokusAttack::gather(Fighter& me) {
    constexpr int variant = 19;
    constexpr int steps = 10;
    constexpr int pause = 30;
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else if (me.on_floor()) {
        moves_.land(me);
    } else if (--me.counter <= 0) {
        me.begin(moves_.speeds(FighterSheets::still));
        me.counter = steps;
        moves_.show_special(me, variant);
        me.part = waits;
        announce(me, pause);
    }
    go_on_after(me, act::fall);
}

void GokusAttack::wait(Fighter& me) {
    constexpr int variant = 20;
    constexpr int steps = 30;
    keep_dark(me);
    if (me.has(FighterMoves::struck)) {
        moves_.be_struck_from_air(me);
    } else if (--me.counter <= 0) {
        moves_.show_special(me, variant);
        me.counter = steps;
    }
    if (moves_.animate(me)) return;
    start_dive(me);
    moves_.animate(me);
}

// Neither too steep nor backwards
int GokusAttack::angle_to_other(const Fighter& me) const {
    constexpr int steepest = eighth / 2;
    constexpr int above_other = 20 * 256;
    constexpr int widest = 128;
    const Fighter& other = moves_.other(me);
    int x = static_cast<std::int16_t>((me.x - other.x) >> 8);
    int y = static_cast<std::int16_t>((me.y + above_other - other.y) >> 8);
    while (x < -widest || x >= widest || y < -widest || y >= widest) {
        x >>= 1;
        y >>= 1;
    }
    int angle = rough_angle(x, y);
    if (angle > steepest && angle <= quarter)
        angle = steepest;
    else if (angle > quarter && angle < half - steepest)
        angle = half - steepest;
    else if (angle > half + steepest && angle <= 3 * quarter)
        angle = half + steepest;
    else if (angle > 3 * quarter && angle < engine::full_turn - steepest)
        angle = engine::full_turn - steepest;
    if (!me.looks_right) return angle >= half && angle <= half + steepest ? 3 * half - angle : angle;
    return angle <= steepest ? half - angle : angle >= engine::full_turn - steepest ? 3 * half - angle : angle;
}

void GokusAttack::fly(Fighter& me) {
    struct Way {
        int x, y;
    };
    // Exactly in the other one there is no angle; the original then reads a number that lies before its table
    const auto wave = engine::sine_wave();
    const Way way = me.angle == nowhere ? Way{255, 32} : Way{wave[static_cast<std::size_t>(me.angle + quarter)] >> 6, wave[static_cast<std::size_t>(me.angle)] >> 6};
    me.speed_x = -way.x * 8 * me.direction();
    me.speed_y = -way.y * 8;
}

void GokusAttack::start_dive(Fighter& me) {
    constexpr int variant = 21;
    constexpr int power = 20;
    constexpr int beam = 17;
    constexpr int shouts = 911;
    constexpr int fires = 313;
    me.begin(moves_.great_speeds(FighterSheets::goku_dives));
    me.angle = angle_to_other(me);
    fly(me);
    moves_.show_special(me, variant);
    me.part = dives;
    me.attacks = me.blow_goes_through = true;
    me.power = power;
    moves_.start_beam({.kind = beam, .age = 1, .angle = me.angle & (engine::full_turn - 1), .from = {-14 * me.direction(), -10}, .side = me.side});
    moves_.sound(shouts);
    moves_.sound(fires);
}

void GokusAttack::dive(Fighter& me) {
    constexpr int power = 20;
    constexpr std::uint32_t meets = found::breaks_guard | found::has_hit | found::blow_is_over | found::blow_was_weaker | found::guard_was_hit | found::is_hit;
    me.attacks = true;
    me.blow_goes_through = false;
    if (me.has(meets)) {
        --me.counter;
        me.power = power;
    }
    const int left = me.counter;
    me.begin(moves_.great_speeds(FighterSheets::goku_dives));
    fly(me);
    me.counter = left;
    if (left > 1) {
        me.blow_goes_through = true;
    } else if (left > 0) {
        me.attacks = false;
        moves_.boxes().add_to(me, moves_.shape(me), box::blow | box::throws_down | box::beam, power);
    } else {
        moves_.start(me, act::fall);
    }
    if ((me.touched & (touch::floor | touch::wall | touch::edge_of_view)) != 0) moves_.start(me, act::fall);
    if (moves_.animate(me)) return;
    moves_.show_special(me, flies);
    moves_.animate(me);
}

}  // namespace game
