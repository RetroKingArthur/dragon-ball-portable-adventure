#pragma once
// In which order everything in the game gets its turn in a step.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/Screens/Screen.hpp"

namespace game {

struct Turn {
    int number = 0;  // the smaller ones come first
    engine::TaskList::Pause in_pause = engine::TaskList::Pause::stops;
    bool maps_wait = false;  // its maps go to the picture at the end of the step, not at once
};
Turn turn_of(const Screen& screen);

}  // namespace game
