#pragma once
// One line of the picture while it is made: every layer paints over what lies behind it. Colours come last, so the layers only write short codes.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <array>
#include <cstdint>

namespace renderers::quick {

// Bits 0 to 8: which colour, first the 256 of the backgrounds, then those of the sprites. Bits 9 to 11: the layer. Bit 12: a sprite one sees through
using Code = std::uint16_t;

inline constexpr Code sprite_colours = 256;
inline constexpr unsigned layer_shift = 9;
inline constexpr Code see_through = 1u << 12;
inline constexpr unsigned sprite_layer = 4;
inline constexpr unsigned backdrop_layer = 5;

constexpr Code code_of(unsigned layer, unsigned colour) { return static_cast<Code>(layer << layer_shift | colour); }
constexpr unsigned layer_bit(unsigned code) { return 1u << (code >> layer_shift & 7); }
constexpr unsigned colour_of(unsigned code) { return code & 511; }

// Most lines need only what is in front; a mixed one needs what lies behind it, too
using Front = Code;
using FrontAndBehind = std::uint32_t;  // the front in the low half

inline void paint(Front& pixel, unsigned code) { pixel = static_cast<Front>(code); }
inline void paint(FrontAndBehind& pixel, unsigned code) { pixel = pixel << 16 | code; }

struct Range {
    int from = 0;
    int to = 0;  // not included
};

template <class Pixel>
using LayerLine = std::array<Pixel, screen_width>;

// Only without mosaic
template <class Pixel>
void paint_background(const Background& background, unsigned number, int y, Range range, LayerLine<Pixel>& out);

}  // namespace renderers::quick
