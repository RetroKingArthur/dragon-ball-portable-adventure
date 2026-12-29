#pragma once
// Our own letters for the pages of the menu that the original does not have: A to Z in capitals, digits and a few signs.

namespace game::menu_letters {

constexpr int width = 5;
constexpr int height = 7;
constexpr int step = width + 1;  // to the next letter

// Anything that is not there is empty, as a space is
bool is_ink(char letter, int x, int y);

}  // namespace game::menu_letters
