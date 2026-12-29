#include "Game/Fight/Rules/BeamReach.hpp"

#include "Engine/Core/Maths/Sine.hpp"

#include <cstdlib>

namespace game {
namespace {

struct Direction {
    int x, y;
};

Direction direction_of(int angle) {
    const auto wave = engine::sine_wave();
    return {wave[static_cast<std::size_t>(angle + engine::full_turn / 4)] >> 6, wave[static_cast<std::size_t>(angle)] >> 6};
}

bool looks_at(const FighterSight& fighter, const FighterSight& other) { return fighter.looks_right ? other.x >= fighter.x : other.x <= fighter.x; }

}  // namespace

std::optional<BeamHit> hit_of_wave(const AimedWave& wave, const BeamTimes& times, const FighterSight& fighter, const FighterSight& other) {
    constexpr int straight_down = engine::full_turn / 4;
    constexpr int straight_up = engine::full_turn / 4 * 3;
    if (wave.angle == straight_down || wave.angle == straight_up || !looks_at(fighter, other)) return {};
    const int faster = wave.family == WaveFamily::thin || (wave.family == WaveFamily::thinner && wave.level < 3) ? 2 : 1;
    const int length = (wave.age - times.start) * faster;
    if (length < 0 || length > (times.end - times.start) * faster) return {};
    BeamHit hit{.throws_down = length > (times.steady - times.start) * faster};
    const Direction way = direction_of(wave.angle);
    const int reach = (length + 3) * 8;
    const int distance = std::abs(other.x - fighter.x) >> 8;
    const int reach_aside = reach * way.x >> 8;
    const bool is_short = (way.x > 0 && distance > reach_aside) || (way.x < 0 && -distance < reach_aside);
    constexpr int strong = 20;
    constexpr int weak = 10;
    if (is_short || (wave.family == WaveFamily::wide && wave.level < 2)) {
        hit.place = {((fighter.x + reach * way.x) >> 8) + wave.from.x, ((fighter.y + reach * way.y) >> 8) + wave.from.y};
        hit.half_size = wave.level + 12;
        hit.power = hit.throws_down ? strong : weak + wave.level * 2;
        return hit;
    }
    // It goes through the other one, and hits him in every fourth step
    if ((fighter.age & 3) != 0) return {};
    const int rise = way.y * distance / way.x;
    const int ahead = way.x > 0 ? 1 : -1;
    hit.place = {(fighter.x >> 8) + ahead * distance, (fighter.y >> 8) + wave.from.y + ahead * rise};
    hit.half_size = wave.level + 8;
    hit.power = hit.throws_down ? strong : weak;
    return hit;
}

std::optional<BeamHit> hit_of_piccolos_beam(const FightBeams::Beam& beam, const FighterSight& fighter, const FighterSight& other) {
    if (beam.age % 2 != 0 || !looks_at(fighter, other)) return {};
    constexpr int last_steps = 74;
    const Direction way = direction_of(beam.angle);
    const int distance = std::abs(other.x - fighter.x) >> 8;
    const bool is_last = beam.age > last_steps;
    return BeamHit{.place = {((fighter.x + way.x * distance) >> 8) + beam.from.x, ((fighter.y + way.y * distance) >> 8) + beam.from.y},
                   .half_size = 32,
                   .power = is_last ? 20 : 10,
                   .throws_down = is_last};
}

}  // namespace game
