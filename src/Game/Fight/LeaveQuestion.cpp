#include "Game/Fight/LeaveQuestion.hpp"

#include <array>

namespace game::leave_question {
namespace {

constexpr int width = 96;
constexpr int height = 32;
constexpr int tile_side = 8;
constexpr std::uint8_t ink = 10;  // the colours of the original's letters, of their shadow and of the box
constexpr std::uint8_t shadow = 7;
constexpr std::uint8_t ground = 5;

// The sprite has two pieces beside each other, each with its tiles row by row
constexpr int first_piece = 64;
int place_of_tile(int column, int row) {
    constexpr int in_first = first_piece / tile_side;
    constexpr int rows = height / tile_side;
    return column < in_first ? row * in_first + column : rows * in_first + row * (width / tile_side - in_first) + column - in_first;
}

}  // namespace

std::vector<std::uint8_t> tiles(const PageLetters& letters, std::string_view text) {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width * height), ground);
    const auto paint = [&](int x, int y, std::uint8_t colour) {
        if (x < width && y < height) pixels[static_cast<std::size_t>(y * width + x)] = colour;
    };
    const std::size_t end = text.find('\n');
    const std::array lines{letters.ink_of(text.substr(0, end)), letters.ink_of(text.substr(end + 1))};
    const bool is_large = TextBooks::first_letter(text).size() > 2;  // Japanese and Korean letters
    const std::array first_rows{is_large ? 5 : 4, is_large ? 19 : 15};
    for (std::size_t i = 0; i < lines.size(); ++i) {
        for (const auto& [x, y] : lines[i]) paint(x + 1, first_rows[i] + y, shadow);
        for (const auto& [x, y] : lines[i]) paint(x, first_rows[i] + y, ink);
    }
    std::vector<std::uint8_t> result(pixels.size() / 2);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; x += 2) {
            const int place = place_of_tile(x / tile_side, y / tile_side) * 32 + y % tile_side * 4 + x % tile_side / 2;
            const auto from = static_cast<std::size_t>(y * width + x);
            result[static_cast<std::size_t>(place)] = static_cast<std::uint8_t>(pixels[from] | pixels[from + 1] << 4);
        }
    return result;
}

}  // namespace game::leave_question
