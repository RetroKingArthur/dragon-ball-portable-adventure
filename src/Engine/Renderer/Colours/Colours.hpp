#pragma once
// Changes the three parts of a colour at once. They are spread over 32 bits, so that each has room to grow.
#include "Engine/Renderer/Frame/Frame.hpp"

namespace renderers::quick {

inline constexpr std::uint32_t spread_bits = 0x03e07c1f;  // red at 0, blue at 10, green at 21

constexpr std::uint32_t spread(std::uint32_t colour) { return (colour | colour << 16) & spread_bits; }
constexpr Colour together(std::uint32_t spread) { return static_cast<Colour>(spread | spread >> 16); }

// The parts are in sixteenths, each up to 16
constexpr Colour mix(Colour above, Colour below, std::uint32_t above_part, std::uint32_t below_part) {
    std::uint32_t sum = (spread(above) * above_part + spread(below) * below_part) >> 4;
    const std::uint32_t too_much = sum & 0x04008020;
    sum |= too_much - (too_much >> 5);
    return together(sum & spread_bits);
}

constexpr Colour darker(Colour colour, std::uint32_t strength) {
    const std::uint32_t parts = spread(colour);
    return together(parts - (parts * strength >> 4 & spread_bits));
}

constexpr Colour brighter(Colour colour, std::uint32_t strength) {
    const std::uint32_t parts = spread(colour);
    return together(parts + ((spread_bits - parts) * strength >> 4 & spread_bits));
}

}  // namespace renderers::quick
