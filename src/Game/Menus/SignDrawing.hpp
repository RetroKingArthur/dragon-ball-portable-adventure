#pragma once
// Draws the signs of buttons with the colours that the original has for its own: beside SELECT and RETURN, and between the letters of texts.
#include "Engine/Input/ButtonSign.hpp"

#include <cstdint>
#include <span>

namespace game {

// A picture of 16 colours in tiles of 8 x 8, as many beside each other as it is wide
struct TilePicture {
    std::span<std::uint8_t> tiles;
    int tiles_in_row;

    void paint(int x, int y, std::uint8_t colour) const;
    std::uint8_t pixel(int x, int y) const;
};

// Over the inside of the round button that is there already
void draw_menu_sign(const TilePicture& picture, const engine::ButtonSign& sign);
// All of the 16 x 16 pixels
void draw_text_sign(const TilePicture& picture, const engine::ButtonSign& sign);

}  // namespace game
