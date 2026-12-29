#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>

namespace engine {

constexpr int full_turn = 1024;

// 16384 times the sine, cut off, for each angle of a turn and a quarter, so that the cosine can be read from it too.
// Made when the program starts: on a small machine it takes as long as two pictures.
inline std::span<const std::int16_t> sine_wave() {
    static const auto wave = [] {
        std::array<std::int16_t, full_turn + full_turn / 4> values{};
        for (std::size_t i = 0; i < values.size(); ++i) values[i] = static_cast<std::int16_t>(16384 * std::sin(2 * std::numbers::pi * static_cast<double>(i) / full_turn));
        return values;
    }();
    return wave;
}

inline int sine(int angle) { return sine_wave()[static_cast<std::size_t>(angle & (full_turn - 1))]; }

}  // namespace engine
