#pragma once
// The small digits for points and times. Their tiles lie at a fixed place among those of the sprites.
#include "Engine/Renderer/Sprites/SpriteList.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace game::small_digits {

inline constexpr int clock_sign = 10;  // follows the digits
inline constexpr std::uint32_t place = engine::SpriteList::sprite_tiles + 0x1800;
inline constexpr int palette = 4;
inline constexpr int width = 8;

constexpr std::uint32_t place_of(int digit) {
    constexpr std::array<std::uint32_t, 11> tiles{32, 5, 37, 14, 18, 19, 44, 45, 76, 77, 238};
    constexpr std::uint32_t tile_size = 32;
    return place + tiles[static_cast<std::size_t>(digit)] * tile_size;
}

// The most that is shown as eight digits
constexpr std::uint32_t limit_points(std::uint32_t points) {
    constexpr std::uint32_t most = 100'000'000;
    return points > most ? most - 1 : points;
}

// All digits, the zeros in front too. A number that is one too large for them gets a 10 as its first digit, which is seen as the sign of a clock.
inline std::vector<int> of(std::uint32_t number, std::size_t count) {
    std::vector<int> digits(count);
    for (std::size_t i = count - 1; i > 0; --i, number /= 10) digits[i] = static_cast<int>(number % 10);
    digits[0] = static_cast<int>(number);
    return digits;
}

// As many nines as there is room for, instead of that sign
inline std::vector<int> without_sign(std::vector<int> digits) {
    if (digits.front() > 9) std::ranges::fill(digits, 9);
    return digits;
}

inline void drop_zeros(std::vector<int>& digits, std::size_t at_least) {
    while (digits.size() > at_least && digits.front() == 0) digits.erase(digits.begin());
}

}  // namespace game::small_digits
