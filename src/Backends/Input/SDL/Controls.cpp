#include "Backends/Input/SDL/Controls.hpp"

namespace platforms::sdl {

using engine::Action;
using engine::InputUse;

void Controls::gamepad_went(std::uint32_t number) {
    // Another one that is still there has to be touched first
    if (controller_.went(number)) was_lost_ |= std::exchange(uses_controller_, false);
}

void Controls::choose_used() {
    const bool key = keyboard_.was_used();
    const bool button = controller_.was_used();
    if (button && use_ != InputUse::keyboard)
        uses_controller_ = true;
    else if (key && use_ != InputUse::controller)
        uses_controller_ = false;
}

// Only of the one that is used: what is held on the other one ends with the change
engine::Actions Controls::held() {
    choose_used();
    engine::Actions actions = used().held();
    // A cross cannot be pressed on two opposite sides, and the game does not expect it
    if (actions.has(Action::left) && actions.has(Action::right)) {
        actions.set(Action::left, false);
        actions.set(Action::right, false);
    }
    if (actions.has(Action::up) && actions.has(Action::down)) {
        actions.set(Action::up, false);
        actions.set(Action::down, false);
    }
    return actions;
}

}  // namespace platforms::sdl
