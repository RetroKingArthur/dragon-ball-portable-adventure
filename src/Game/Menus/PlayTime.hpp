#pragma once
#include <array>
#include <cstdint>

namespace game {

// Two digits for the hours, two for the minutes
inline std::array<int, 4> play_time_digits(std::uint32_t steps) {
    const std::uint32_t all_minutes = steps / 60 / 60;
    const std::uint32_t hours = all_minutes / 60;
    const std::uint32_t minutes = all_minutes % 60;
    const auto digit = [](std::uint32_t value) { return static_cast<int>(static_cast<std::uint8_t>(value)); };
    return {digit(hours / 10), digit(hours % 10), digit(minutes / 10), digit(minutes % 10)};
}

}  // namespace game
