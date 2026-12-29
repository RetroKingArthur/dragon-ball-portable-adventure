#pragma once
// Whole-number maths of the game: the results are part of how it plays, so they are exact to the last bit.
#include <cstdint>

namespace engine {

// The largest whole number whose square is not above `value`.
std::uint32_t square_root(std::uint32_t value);

// The direction of (x, y), a full circle is 65536. Slightly inexact in the same way as the original, which adds up the first eight terms of a series.
std::uint16_t direction(std::int16_t x, std::int16_t y);

}  // namespace engine
