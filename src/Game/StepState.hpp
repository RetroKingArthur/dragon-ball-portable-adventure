#pragma once
// What the main loop and all parts of the game tell each other.
#include "Engine/Input/Buttons.hpp"

#include <cstdint>

namespace game {

struct StepState {
    // The buttons as the game sees them in this step: whoever has used one can hide it from the others
    engine::Buttons::Bits held = 0;
    engine::Buttons::Bits pressed = 0;
    engine::Buttons::Bits released = 0;
    engine::Buttons::Bits repeated = 0;

    std::uint32_t random = 0;
    std::uint32_t pictures_shown = 0;

    // Only what belongs to the pause runs. From the next step on it goes on, and the picture behind stays
    bool paused = false;
    bool pause_goes_on = false;
    bool pause_is_wanted = false;  // without a button, see Game::ask_for_pause
};

}  // namespace game
