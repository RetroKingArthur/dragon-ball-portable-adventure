#pragma once
// Letters of 3 x 6 pixels, as in SELECT and RETURN of the menus: A to Z in capitals, digits, + and -.
#include <string_view>

namespace game::small_letters {

constexpr int width = 3;
constexpr int height = 6;
constexpr int step = width + 1;  // to the next letter

// Anything that is not there is empty
bool is_ink(char letter, int x, int y);

inline int width_of(std::string_view text) { return text.empty() ? 0 : static_cast<int>(text.size()) * step - 1; }

}  // namespace game::small_letters
