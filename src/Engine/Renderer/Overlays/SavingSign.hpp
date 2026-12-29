#pragma once
// The sign for saving, in pixels of the machine: a small disk, bright with a dark edge.
#include <array>
#include <cstdint>

namespace renderers::saving_sign {

inline constexpr int width = 11;
inline constexpr int height = 11;
inline constexpr std::uint8_t bright = 0xd0;  // of 255; the edge is black

inline constexpr std::array<const char*, height> rows{
    " ######### ",
    "#oo#ooo#oo#",
    "#oo#oo##oo#",
    "#oo#####oo#",
    "#ooooooooo#",
    "#oo#####oo#",
    "#oo#ooo#oo#",
    "#oo#ooo#oo#",
    "#oo#ooo#oo#",
    "#oo#ooo#oo#",
    " ######### ",
};

// Calls `draw(x, y, width, is_bright)` for each piece of a row
template <class Draw>
void for_each_piece(Draw draw) {
    for (int y = 0; y < height; ++y) {
        const char* const row = rows[static_cast<std::size_t>(y)];
        for (int x = 0; x < width;) {
            int end = x + 1;
            while (end < width && row[end] == row[x]) ++end;
            if (row[x] != ' ') draw(x, y, end - x, row[x] == 'o');
            x = end;
        }
    }
}

}  // namespace renderers::saving_sign
