#pragma once
// What the choices of fighters, against the computer or another player, have in common.
#include "Game/Input.hpp"
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Versus/FightOptions.hpp"
#include "Game/Versus/FighterList.hpp"

#include <algorithm>

namespace game {

// The directions repeat themselves, the others do not
inline Actions menu_buttons(const Input& input) {
    Actions buttons;
    for (unsigned i = 0; i < static_cast<unsigned>(Action::count); ++i) {
        const auto action = static_cast<Action>(i);
        const bool is_direction = action == Action::up || action == Action::down || action == Action::left || action == Action::right;
        buttons.set(action, (is_direction ? input.repeated : input.pressed).has(action));
    }
    return buttons;
}

// With L or R held, left and right change the colours
inline bool asks_for_colours(const Input& input) {
    const Actions buttons = menu_buttons(input);
    return (input.held.has(Action::charge) || input.held.has(Action::guard)) && (buttons.has(Action::left) || buttons.has(Action::right));
}

// Where the cursor goes, with its sound
std::size_t move_among(const FighterList& list, engine::sound::SoundMachine& sound, std::size_t fighter, const Actions& buttons, std::size_t side);

// The picture of the stage takes the colours of a small picture in the list, which is hidden, but not those of the figure on the left
int palette_beside(const FighterLook& left);

// For the screen before the fight, and for the fight
void keep_choice(FightChoice& fight, const FighterLooks& looks, const std::array<Contestant, 2>& contestants, const FightRules& rules);

}  // namespace game
