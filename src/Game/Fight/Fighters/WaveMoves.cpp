#include "Game/Fight/Fighters/FighterParts.hpp"

namespace game {

bool WaveMoves::start(Fighter& me, int what) {
    if (what != act::fire_wave) return false;
    me.state = what;
    me.wave_level = (me.charge >> 8) - 1;
    start_wave(me);
    me.energy -= FighterMoves::one_level;
    return true;
}

bool WaveMoves::step(Fighter& me) {
    if (me.state != act::fire_wave) return false;
    const int part = me.part;
    if (me.has(FighterMoves::struck)) {
        if (me.in_air)
            moves_.be_struck_from_air(me);
        else
            moves_.be_struck(me);
        moves_.animate_on(me);
    } else if (part == aims) {
        step_aim(me);
    } else if (part == fires) {
        step_fire(me);
    } else if (!moves_.animate(me)) {
        leave(me);
    }
    return true;
}

void WaveMoves::show_glow(const Fighter& me) const {
    const int y = (me.y >> 8) + (me.in_air ? (me.speed_y >> 8) + 8 : 0);
    moves_.show_lasting(moves_.sheet(me).waves.glow, me, me.x >> 8, y);
}

void WaveMoves::start_wave(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    me.part = aims;
    if (sheet.waves.glow != 0) show_glow(me);
    if (sheet.waves.glow_steps != 0) me.counter = 0;
    if (sheet.waves.aims_by_orders)
        FighterMoves::aim_by_orders(me);
    else
        FighterMoves::aim_ahead(me);
    moves_.show_special(me, sheet.waves.aim.at(static_cast<std::size_t>(me.aim)).begins);
    if (!sheet.voices.blows.empty()) moves_.sound(sheet.voices.waves.at(me.wave_level < 3 ? 0 : 1));
}

void WaveMoves::step_aim(Fighter& me) {
    const FighterSheet::Waves& waves = moves_.sheet(me).waves;
    if (waves.glow_steps != 0) ++me.counter;
    if (waves.glow != 0 && (waves.glow_steps == 0 || me.counter < waves.glow_steps)) show_glow(me);
    if (moves_.animate(me)) return;
    start_fire(me);
    moves_.animate(me);
}

// In the air it throws him back, or up if he fires down
void WaveMoves::start_fire(Fighter& me) {
    constexpr int half_turn = 512;
    me.part = fires;
    me.age = 0;
    me.begin(moves_.speeds(me.in_air ? FighterSheets::wave : FighterSheets::still));
    if (me.in_air) {
        if (me.angle > 0 && me.angle < half_turn) me.speed_y = -me.speed_y;
        if (me.angle > half_turn) me.speed_y *= 2;
    }
    moves_.show_special(me, moves_.sheet(me).waves.aim.at(static_cast<std::size_t>(me.aim)).fires);
}

void WaveMoves::step_fire(Fighter& me) {
    constexpr int spark = 12;
    constexpr int dust = 13;
    const FighterSheet::Waves& waves = moves_.sheet(me).waves;
    me.attacks = true;
    const bool is_wide = static_cast<WaveFamily>(waves.family) == WaveFamily::wide;
    if (moves_.fire_wave(me, me.wave_level, me.age)) {
        me.part = ends;
        me.age = 0;
        moves_.show_special(me, waves.aim.at(static_cast<std::size_t>(me.aim)).ends);
    }
    if (is_wide && !me.in_air && moves_.moment().steps % 32 == 0) {
        const int behind = moves_.shape(me).left * me.direction();
        moves_.effect_at_feet(dust, me, FighterMoves::Turned::as_he, behind);
        moves_.effect_at_feet(spark, me, FighterMoves::Turned::as_he, behind);
    }
    ++me.age;
    moves_.animate_on(me);
}

void WaveMoves::leave(Fighter& me) {
    const FighterSheet& sheet = moves_.sheet(me);
    if (me.in_air) {
        moves_.start(me, act::fall);
        me.begin(sheet.speeds[FighterSheet::jump_high]);
        me.speed_x = me.speed_y = me.change_x = me.counter = 0;
    } else {
        moves_.start(me, act::stand);
        me.speeds = &sheet.speeds[FighterSheet::jump];
    }
    moves_.animate(me);
}

}  // namespace game
