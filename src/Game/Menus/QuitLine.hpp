#pragma once
// The line that the pause menus have and those of the original do not: leave the story for the main menu.
#include <array>
#include <cstdint>
#include <string_view>

namespace game::quit_line {

inline constexpr int width = 72;  // in pixels; one tile high, as the other lines
inline constexpr std::uint8_t ink = 10;  // the number of its colour; the original's lines have 8 and 9

// Nine tiles, one behind the other. They stay where they are
using Tiles = std::array<std::uint8_t, width / 8 * 32>;
const Tiles& tiles(std::string_view language);

}  // namespace game::quit_line
