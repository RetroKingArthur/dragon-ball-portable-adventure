#pragma once
// The numbers of the level that is played, and of who plays it.
#include "Game/Levels/LevelState.hpp"
#include "Game/Things/PlayerState.hpp"

#include <array>

namespace game {

struct PlayedLevel {
    LevelState state{};
    PlayerState player{};
    std::uint16_t speed = 0;                // of a level that moves by itself
    std::array<std::uint16_t, 3> beaten{};  // of each group of enemies
    std::uint8_t map_place = 0;             // on the map of the world, where a level was chosen last
};

}  // namespace game
