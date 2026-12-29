#pragma once
// Where the end of a beam hits.
#include "Game/Fight/Display/FightBeams.hpp"

#include <optional>

namespace game {

struct BeamHit {
    FightCamera::Place place;
    int half_size = 0;
    int power = 0;
    bool throws_down = false;
};

// The four families of waves
enum class WaveFamily : std::uint8_t { wide = 1, thin = 5, thinner = 9, spiral = 13 };

struct AimedWave {
    WaveFamily family = WaveFamily::wide;
    int level = 0;  // 0 to 3
    int age = 0;
    int angle = 0;
    FightCamera::Place from;
    int kind() const { return static_cast<int>(family) + level; }
};

std::optional<BeamHit> hit_of_wave(const AimedWave& wave, const BeamTimes& times, const FighterSight& fighter, const FighterSight& other);
// Piccolo's great attack reaches the other one at once
std::optional<BeamHit> hit_of_piccolos_beam(const FightBeams::Beam& beam, const FighterSight& fighter, const FighterSight& other);

}  // namespace game
