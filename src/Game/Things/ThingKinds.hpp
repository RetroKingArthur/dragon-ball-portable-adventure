#pragma once
// Which thing stands for which entry in the list of a level.
#include "Game/Things/PlacedThing.hpp"

#include <memory>

namespace game {

std::unique_ptr<Thing> make_placed_thing(Surroundings& around, const ThingPlace& place);

}  // namespace game
