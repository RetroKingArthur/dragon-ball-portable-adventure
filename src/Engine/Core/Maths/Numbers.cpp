#include "Engine/Core/Maths/Numbers.hpp"

#include <array>

namespace engine {
namespace {

constexpr std::int32_t eighth = 0x2000;
constexpr std::int32_t quarter = 0x4000;

// The arc tangent of a slope between -1 and 1, given in 1/16384.
std::int32_t arc_tangent(std::int32_t slope) {
    // Coefficients of the series for x / (1 + x * x), scaled to the circle of 65536
    static constexpr std::array<std::int32_t, 7> series{0x390, 0x91c, 0xfb6, 0x16aa, 0x2081, 0x3651, 0xa2f9};
    const std::int32_t square = -((slope * slope) >> 14);
    std::int32_t sum = 0xa9;
    for (const std::int32_t term : series) sum = ((sum * square) >> 14) + term;
    return (slope * sum) >> 16;
}

}  // namespace

std::uint32_t square_root(std::uint32_t value) {
    std::uint32_t root = 0;
    for (std::uint32_t bit = 1u << 15; bit != 0; bit >>= 1) {
        const std::uint32_t next = root | bit;
        if (std::uint64_t{next} * next <= value) root = next;
    }
    return root;
}

std::uint16_t direction(std::int16_t x16, std::int16_t y16) {
    const std::int32_t x = x16;
    const std::int32_t y = y16;
    if (y == 0) return x >= 0 ? 0 : 0x8000;
    if (x == 0) return y >= 0 ? 0x4000 : 0xc000;
    const auto slope = [](std::int32_t over, std::int32_t under) { return arc_tangent((over * quarter) / under); };
    if (y >= 0) {
        if (x >= 0 && x >= y) return static_cast<std::uint16_t>(slope(y, x));
        if (x < 0 && -x >= y) return static_cast<std::uint16_t>(slope(y, x) + 4 * eighth);
        return static_cast<std::uint16_t>(2 * eighth - slope(x, y));
    }
    if (x <= 0 && -x > -y) return static_cast<std::uint16_t>(slope(y, x) + 4 * eighth);
    if (x > 0 && x >= -y) return static_cast<std::uint16_t>(slope(y, x) + 8 * eighth);
    return static_cast<std::uint16_t>(6 * eighth - slope(x, y));
}

}  // namespace engine
