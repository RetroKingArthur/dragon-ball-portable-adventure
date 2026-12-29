#include "Game/Fight/SeriesEnd.hpp"

namespace game {
namespace {

constexpr int stage_width = 512 * 256;
constexpr int steps_down = 203;
constexpr int falls_down = 208;
constexpr int dust = 13;

}  // namespace

void SeriesEnd::step_beaten(Fighter& me) {
    constexpr int is_struck = 29;
    constexpr int touches_down = 40;
    constexpr int hard = 2;
    constexpr int shake_steps = 13;
    constexpr int hit = 4;
    constexpr int hard_hit = 205;
    constexpr int falls_shake = 4;
    if (me.state == waits) {
        moves_.face_other(me);
    } else if (me.state == is_hit) {
        me.health = me.guard = 0;
        moves_.show(me, is_struck);
        me.begin(moves_.speeds(FighterSheets::still));
        moves_.camera().shake(hard);
        moves_.effect(hit, me, FighterMoves::Turned::as_he, me.x >> 8, (me.y >> 8) - 16);
        moves_.sound(hard_hit);
        me.shake = hard;
        me.shake_left = shake_steps;
        moves_.moment().flashes_white = true;
        me.state = reels;
    } else if (me.state == falls && me.on_floor()) {
        moves_.start(me, act::come_to);
        me.state = lies;
    }
    if (moves_.animate(me)) return;
    if (me.state == reels) {
        moves_.start(me, act::be_beaten);
        me.state = falls;
    } else if (me.state == lies) {
        me.show(touches_down);
        moves_.sound(falls_down);
        moves_.camera().shake(falls_shake);
        me.is_busy = false;
    }
    moves_.animate(me);
}

void SeriesEnd::step_return(Fighter& me) {
    constexpr int cheers_variant = 45;
    constexpr int cheers_for = 180;
    constexpr int cries_until = 120;
    switch (me.state) {
        case begins:
            moves_.start(me, act::get_up);
            me.state = gets_up;
            break;
        case jumps: jump(me); break;
        case vanishes: vanish(me); break;
        case charges: charge(me); break;
        case fires: fire(me); break;
        case stands:
            if (--me.counter > 0) break;
            moves_.show(me, cheers_variant);
            me.counter = cheers_for;
            me.state = cheers;
            break;
        case cheers: {
            const FighterSheet::Voices& voices = moves_.sheet(me).voices;
            if (--me.counter <= 0) me.is_busy = false;
            if (cries_until - voices.wins_after == me.counter && !voices.blows.empty()) moves_.sound(voices.wins);
            break;
        }
        default: break;
    }
    if (moves_.animate(me)) return;
    begin_next(me);
    moves_.animate(me);
}

// What follows at the end of an animation
void SeriesEnd::begin_next(Fighter& me) {
    constexpr int fires_variant = 17;
    constexpr int stands_for = 120;
    switch (me.state) {
        case gets_up: start_way(me); break;
        case charges: me.show(moves_.sheet(me).charge.goes_on); break;
        case aims:
            if (has_own_wave(me)) me.show(fires_variant);
            me.counter = 0;
            me.state = fires;
            me.charge = 0;
            moves_.sound(moves_.sheet(me).voices.waves[1]);
            break;
        case ends_wave:
            me.orders = 0;
            moves_.start(me, act::stand);
            me.state = stands;
            me.counter = stands_for;
            break;
        default: break;
    }
}

// Behind the other one; if there is no room, he jumps before him
void SeriesEnd::start_way(Fighter& me) {
    constexpr int distance = 120 * 256;
    constexpr int steps_of_jump = 60;
    constexpr int jumps_variant = 8;
    constexpr int steps = 30;
    constexpr int vanishes_sound = 303;
    const Fighter& other = moves_.other(me);
    const int goal = other.x - other.direction() * distance;
    if (goal < 0 || goal >= stage_width) {
        me.to_x = me.x + me.direction() * (other.x + distance);
        FighterMoves::take_place_of_picture(me);
        me.begin(moves_.sheet(me).speeds[FighterSheet::jump]);
        me.to_x /= steps_of_jump;
        me.counter = 0;
        me.y -= moves_.shape_in_air(me).bottom * 256;
        me.state = jumps;
        me.show(jumps_variant);
        return;
    }
    me.to_x = me.x - goal;
    FighterMoves::take_place_of_picture(me);
    me.from_x = me.x;
    me.from_y = me.to_y = me.y;
    me.show(0);
    me.begin(moves_.speeds(FighterSheets::still));
    me.counter = steps;
    moves_.sound(vanishes_sound);
    me.state = vanishes;
}

void SeriesEnd::start_charge(Fighter& me) {
    constexpr int steps = 30;
    me.charge = 0;
    me.energy = me.energy_cells * FighterMoves::one_level;
    me.state = charges;
    moves_.show_special(me, moves_.sheet(me).charge.begins);
    me.counter = steps;
}

void SeriesEnd::jump(Fighter& me) {
    constexpr int steps = 60;
    moves_.face_other(me);
    if (me.counter >= steps) {
        me.y = FighterMoves::floor_y;
        moves_.sound(steps_down);
        moves_.dust_on_both_sides(dust, me);
        me.begin(moves_.speeds(FighterSheets::still));
        start_charge(me);
    } else {
        me.show(FighterMoves::variant_in_air(me));
        me.x += me.to_x;
        ++me.counter;
    }
}

void SeriesEnd::vanish(Fighter& me) {
    if (me.counter == 0) {
        start_charge(me);
    } else {
        const bool is_here = (me.counter & 2) != 0;
        me.weight = FighterSight::not_there;
        me.has_no_body = true;
        me.x = is_here ? me.from_x : me.to_x;
        me.y = is_here ? me.from_y : me.to_y;
        --me.counter;
    }
    moves_.face_other(me);
}

void SeriesEnd::charge(Fighter& me) {
    constexpr int in_a_step = 8;
    constexpr int aims_variant = 16;
    const FighterSheet& sheet = moves_.sheet(me);
    const int level = me.charge >> 8;
    const int most = me.energy_cells * FighterMoves::one_level;
    me.has_no_body = false;
    me.weight = 0;
    if (moves_.moment().steps % 16 == 0) moves_.sound(sheet.charge.sounds.at(static_cast<std::size_t>(level)));
    if (me.character == mercenary_tao) moves_.show_lasting(sheet.charge.effect + level, me, (me.x >> 8) + sheet.charge.x * me.direction(), (me.y >> 8) + sheet.charge.y);
    me.charge += in_a_step;
    if (me.charge < most) return;
    me.charge = most;
    me.state = aims;
    moves_.show_special(me, has_own_wave(me) ? aims_variant : me.sprite.animation.variant);
    FighterMoves::aim_ahead(me);
}

void SeriesEnd::fire(Fighter& me) {
    constexpr int strongest = 3;
    constexpr int ends_variant = 18;
    constexpr int reaches_after = 10;
    constexpr int piccolos_reaches_after = 14;
    if (!has_own_wave(me)) return;
    const bool is_tao = me.character == mercenary_tao;
    if (moves_.fire_wave(me, strongest, me.counter)) {
        me.state = ends_wave;
        me.show(ends_variant);
        if (is_tao) me.counter = 0;
    } else if (++me.counter == (is_tao ? reaches_after : piccolos_reaches_after)) {
        moves_.other(me).state = is_hit;
    }
}

}  // namespace game
