#include "Engine/Renderer/Pictures/Picture.hpp"

#include <algorithm>

namespace engine {

void Picture::mirror() {
    constexpr std::uint16_t mirrored = 0x400;
    for (auto row = map.begin(); row != map.end(); row += width) std::reverse(row, row + width);
    for (std::uint16_t& cell : map) cell ^= mirrored;
}

void Picture::set_palette(int palette) {
    for (std::uint16_t& cell : map) cell = static_cast<std::uint16_t>((cell & 0xfff) | palette << 12);
}

void Picture::move_tiles(int tiles_before) {
    for (std::uint16_t& cell : map) cell = static_cast<std::uint16_t>(cell + tiles_before);
}

void Picture::keep_colours(int first_row, int rows) {
    const auto first = colours.begin() + first_row * row_of_colours;
    colours = {first, first + rows * row_of_colours};
}

}  // namespace engine
