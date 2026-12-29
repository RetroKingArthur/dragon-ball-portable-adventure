#pragma once
#include "Game/Player/Player.hpp"

namespace game {

// He is there with what he has when a level begins, and appears in it
void arrive(Player& player);
// What differs from character to character is as the one says that he is now
void take_shape(Player& player);

}  // namespace game
