#pragma once
// A part of the game that shows something and reacts to the buttons: a menu, the logos, a box that is open over a menu.
#include "Game/Input.hpp"

namespace game {

class Screen {
public:
    Screen() = default;
    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;
    virtual ~Screen() = default;

    // Once, when it takes its place among the others
    virtual void begin() {}
    // One step, 1/60 second. False when the screen has ended.
    virtual bool step(const Input& input) = 0;
};

}  // namespace game
