#pragma once
// What the pause menu asks before one of two players leaves. The original has only a question about what would not be saved, and this one takes its place.
#include "Game/Menus/PageLetters.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

namespace game::leave_question {

// Of the sprite with the original's three lines, 96 x 32 pixels. `text`: two lines
std::vector<std::uint8_t> tiles(const PageLetters& letters, std::string_view text);
inline constexpr int room = 0x320;  // of that sprite in the pause menu

}  // namespace game::leave_question
