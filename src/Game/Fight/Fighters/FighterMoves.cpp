#include "Game/Fight/Fighters/FighterMoves.hpp"

#include "Game/Fight/Fighters/FighterParts.hpp"
#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"
#include "Game/Fight/Pilots/Orders.hpp"

#include <stdexcept>
#include <string>
#include <utility>

namespace game {

FighterMoves::FighterMoves(const ScreenTools& tools, const FightData& data, FightMoment& moment, Surroundings around, TwoFighters& two)
    : tools_(tools),
      data_(data),
      moment_(moment),
      around_(std::move(around)),
      two_(two),
      parts_{std::make_unique<GroundMoves>(*this),  std::make_unique<AirMoves>(*this),  std::make_unique<StruckMoves>(*this),
             std::make_unique<Blows>(*this),        std::make_unique<StormMoves>(*this), std::make_unique<GrippedMoves>(*this),
             std::make_unique<WaveMoves>(*this),    std::make_unique<GreatAttacks>(*this)},
      great_attacks_(static_cast<const GreatAttacks&>(*parts_.back())) {}

FighterMoves::~FighterMoves() = default;

void FighterMoves::start(Fighter& me, int what) {
    for (const auto& part : parts_)
        if (part->start(me, what)) return;
    throw std::runtime_error("a fighter cannot begin " + std::to_string(what));
}

void FighterMoves::step(Fighter& me) {
    for (const auto& part : parts_)
        if (part->step(me)) return;
    throw std::runtime_error("a fighter does not know state " + std::to_string(me.state));
}

void FighterMoves::be_struck(Fighter& me) {
    if (me.has(found::is_caught)) return start(me, act::be_gripped);
    if (me.has(found::is_caught_second)) return start(me, act::be_held);
    if (me.has(found::is_caught_third)) return start(me, act::be_caught);
    if (me.has(found::guard_was_hit)) return start(me, act::hold_out);
    if (me.has(box::throws_down)) return start(me, act::fly_away);
    if (me.has(box::throws_up)) return start(me, act::fly_up);
    if (me.has(box::cannot_be_parried)) return start(me, act::crumple);
    if (me.has(found::is_hit)) start(me, act::be_struck);
}

void FighterMoves::be_struck_from_air(Fighter& me) {
    if (me.has(found::is_caught)) return start(me, act::be_gripped);
    if (me.has(found::is_caught_second)) return start(me, act::be_held);
    if (me.has(found::is_caught_third)) return start(me, act::be_caught);
    if (me.has(found::guard_was_hit | found::blow_was_weaker)) return start(me, act::hold_out_in_air);
    if (me.has(box::throws_up)) return start(me, act::fly_up);
    if (me.has(box::throws_down)) return start(me, act::fly_away);
    if (me.has(box::throws_from_above)) return start(me, act::be_slammed);
    if (me.has(found::is_hit)) start(me, act::be_struck_in_air);
}

void FighterMoves::face_other(Fighter& me) const {
    const Fighter& he = other(me);
    if (!he.has_no_body && me.x != he.x) me.turn(me.x < he.x);
}

void FighterMoves::face_other_in_air(Fighter& me) const {
    const bool before = me.looks_right;
    me.turn(me.x <= other(me).x);
    if (before == me.looks_right) return;
    me.speed_x = -me.speed_x;
    me.change_x = -me.change_x;
}

void FighterMoves::take_place_of_picture(Fighter& me) {
    me.x += me.boxes[0].left * 256 * me.direction();
    me.y += me.boxes[0].top * 256 * me.direction();  // the original's mistake: up or down, by where he looks
}

namespace {

constexpr int quarter = 256;  // of a turn
int ahead(const Fighter& me) { return me.looks_right ? 0 : 2 * quarter; }

}  // namespace

void FighterMoves::aim_ahead(Fighter& me) {
    constexpr int fires_downwards = 10;
    constexpr int down_from_air = 1;
    constexpr int ahead_in_air = 2;
    constexpr int ahead_on_ground = 4;
    const bool downwards = me.in_air && me.character == fires_downwards;
    me.angle = downwards ? quarter - me.direction() * quarter / 2 : ahead(me);
    me.aim = downwards ? down_from_air : me.in_air ? ahead_in_air : ahead_on_ground;
}

void FighterMoves::aim_by_orders(Fighter& me) {
    const int up = 3 * quarter + me.direction() * quarter / 2;
    const int down = quarter - me.direction() * quarter / 2;
    if (me.wants(order::up)) {
        me.angle = up;
        me.aim = me.in_air ? 0 : 3;
    } else if (me.in_air && me.wants(order::down)) {
        me.angle = down;
        me.aim = 1;
    } else {
        me.angle = ahead(me);
        me.aim = me.in_air ? 2 : 4;
    }
}

bool FighterMoves::can_do_great_attack(const Fighter& me) const { return great_attacks_.can(me); }

bool FighterMoves::time_is_over() const { return around_.bars->seconds() == 0; }

void FighterMoves::effect(int kind, const Fighter& me, Turned turned, int x, int y) const {
    FightEffects::Look look;
    if (turned == Turned::as_he || turned == Turned::as_he_upside_down)
        look = {.see_through = me.sprite.kind == engine::Sprite::Kind::see_through, .mirrored = me.sprite.mirrored, .upside_down = me.sprite.upside_down || turned == Turned::as_he_upside_down};
    else
        look.mirrored = turned == Turned::left || (turned == Turned::against_him && !me.sprite.mirrored);
    around_.effects->add(kind, look, {static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)});
}

void FighterMoves::dust_on_both_sides(int kind, const Fighter& me) const {
    effect_at_feet(kind, me, Turned::left, -shape(me).left);
    effect_at_feet(kind, me, Turned::right, shape(me).left);
}

void FighterMoves::show_lasting(int kind, const Fighter& me, int x, int y) const {
    around_.effects->show_for(static_cast<FightEffects::Owner>(me.side), kind,
                              {.see_through = me.sprite.kind == engine::Sprite::Kind::see_through, .mirrored = me.sprite.mirrored, .upside_down = me.sprite.upside_down},
                              {static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)});
}

bool FighterMoves::add_beam(const FightBeams::Beam& beam) const {
    if (!has_room_for_beam()) return false;
    around_.beams->add(beam);
    return beam.age >= data_.beams.most_time(beam.kind);
}

bool FighterMoves::fire_wave(Fighter& me, int level, int age) const {
    if (!has_room_for_beam()) return false;
    const FighterSheet::Waves& waves = sheet(me).waves;
    const FighterSheet::Waves::Aim& aim = waves.aim.at(static_cast<std::size_t>(me.aim));
    const AimedWave wave{.family = static_cast<WaveFamily>(waves.family), .level = level, .age = age, .angle = me.angle, .from = {aim.x * me.direction(), aim.y}};
    around_.beams->add({.kind = wave.kind(), .age = age, .angle = wave.angle, .from = wave.from, .side = me.side});
    const BeamTimes& times = data_.beams.times(level, me.character);
    hit_with(me, hit_of_wave(wave, times, around_.sight.fighter(me.side), around_.sight.fighter(1 - me.side)));
    return age >= times.end;
}

void FighterMoves::hit_with(Fighter& me, const std::optional<BeamHit>& hit) const {
    if (!hit) return;
    const auto edge = [](int value) { return static_cast<int>(static_cast<std::int16_t>(value)); };
    boxes().add(me.side, {.left = edge(hit->place.x - hit->half_size),
                          .top = edge(hit->place.y - hit->half_size),
                          .right = edge(hit->place.x + hit->half_size),
                          .bottom = edge(hit->place.y + hit->half_size),
                          .meaning = box::beam | box::blow | (hit->throws_down ? box::throws_down : 0),
                          .counter = hit->power});
    me.power = hit->power;
}

void FighterMoves::land(Fighter& me) {
    constexpr int steps_down = 203;
    constexpr int dust = 13;
    constexpr int lands = 11;
    start(me, act::stand);
    show(me, lands);
    sound(steps_down);
    dust_on_both_sides(dust, me);
}

bool FighterMoves::do_special(Fighter& me, bool stands_in_air) {
    if (can_do_great_attack(me)) {
        start(me, act::do_great_attack);
        return true;
    }
    if (!me.wants(order::let_go) || !sheet(me).charges || me.charge < one_level) return false;
    if (stands_in_air) me.speed_x = me.speed_y = 0;
    start(me, act::fire_wave);
    return true;
}

int FighterMoves::variant_in_air(const Fighter& me) {
    constexpr int rises = 8;
    constexpr int turns = 9;
    constexpr int falls = 10;
    return me.speed_y > 256 ? falls : me.speed_y < -256 ? rises : turns;
}

void FighterMoves::steer(Fighter& me) { me.change_x = me.wants(order::forward) ? me.speeds->change_x : me.wants(order::back) ? -me.speeds->change_x : 0; }

}  // namespace game
