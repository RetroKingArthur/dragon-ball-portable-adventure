#pragma once
// Fights that begin on the map of the world: at some places several come one after the other.
#include "Game/Saving/Save.hpp"

namespace game {

enum class AfterFight : std::uint8_t { nothing, next_fight, map };

// The fight that is set in the saved game was won, in the story or as a level that was chosen
AfterFight after_story_fight(const Save& save);
AfterFight after_chosen_fight(const Save& save);

}  // namespace game
