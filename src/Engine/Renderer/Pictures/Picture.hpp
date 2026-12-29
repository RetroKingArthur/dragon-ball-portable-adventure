#pragma once
// A full picture, made of tiles, and what can be changed about it before it is shown.
#include "Engine/Renderer/Colours/Palettes.hpp"

#include <cstdint>
#include <vector>

namespace engine {

struct Picture {
    static constexpr int row_of_colours = 16;

    int width = 0;  // in tiles
    int height = 0;
    std::vector<std::uint8_t> tiles;  // of 8 x 8 pixels, two pixels in a byte
    std::vector<std::uint16_t> map;   // row by row: number of the tile, 0x400: mirrored, 0x800: upside down, and the palette in the highest four bits
    std::vector<Colour> colours;

    void mirror();
    // Every tile uses this one of the 16 palettes
    void set_palette(int palette);
    // Its tiles lie behind so many others
    void move_tiles(int tiles_before);
    // Only these rows of its colours are left
    void keep_colours(int first_row, int rows);
};

}  // namespace engine
