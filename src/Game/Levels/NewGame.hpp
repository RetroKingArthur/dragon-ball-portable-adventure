#pragma once
// Every kind of game that is played in levels begins here, with nothing left of the one before.
#include "Game/Things/Surroundings.hpp"

namespace game {

enum class GameKind : std::uint8_t { story, chosen_level, boss_parade, small_fry };

// `seed`: the same numbers come by chance after the same one
void begin_game(Surroundings& around, GameKind kind, const Input& input, std::uint32_t seed);

}  // namespace game
