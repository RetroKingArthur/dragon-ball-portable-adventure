#include "Game/Menus/SignDrawing.hpp"

#include "Game/Menus/MenuLetters.hpp"
#include "Game/Menus/SmallLetters.hpp"

#include <algorithm>
#include <array>
#include <string_view>

namespace game {
namespace {

using Kind = engine::ButtonSign::Kind;

struct Drawing {
    std::array<std::string_view, 6> rows;
};

constexpr Drawing cross{{"#....#", ".#..#.", "..##..", "..##..", ".#..#.", "#....#"}};
constexpr Drawing circle{{".####.", "#....#", "#....#", "#....#", "#....#", ".####."}};
constexpr Drawing square{{"######", "#....#", "#....#", "#....#", "#....#", "######"}};
constexpr Drawing triangle{{"..##..", "..##..", ".#..#.", ".#..#.", "#....#", "######"}};
// One pixel less, for the menus
constexpr Drawing small_cross{{"#...#", ".#.#.", "..#..", "..#..", ".#.#.", "#...#"}};
constexpr Drawing small_circle{{".###.", "#...#", "#...#", "#...#", "#...#", ".###."}};

const Drawing* shape_of(Kind kind) {
    switch (kind) {
    case Kind::cross: return &cross;
    case Kind::circle: return &circle;
    case Kind::square: return &square;
    case Kind::triangle: return &triangle;
    default: return nullptr;
    }
}

void draw(const TilePicture& picture, const Drawing& drawing, int left, int top, std::uint8_t colour) {
    for (std::size_t y = 0; y < drawing.rows.size(); ++y)
        for (std::size_t x = 0; x < drawing.rows[y].size(); ++x)
            if (drawing.rows[y][x] == '#') picture.paint(left + static_cast<int>(x), top + static_cast<int>(y), colour);
}

void write_small(const TilePicture& picture, std::string_view text, int left, int top, std::uint8_t colour) {
    for (const char letter : text) {
        for (int y = 0; y < small_letters::height; ++y)
            for (int x = 0; x < small_letters::width; ++x)
                if (small_letters::is_ink(letter, x, y)) picture.paint(left + x, top + y, colour);
        left += small_letters::step;
    }
}

void write_large(const TilePicture& picture, char letter, int left, int top, std::uint8_t colour) {
    for (int y = 0; y < menu_letters::height; ++y)
        for (int x = 0; x < menu_letters::width; ++x)
            if (menu_letters::is_ink(letter, x, y)) picture.paint(left + x, top + y, colour);
}

// --- In the texts

// Among the colours of the letters
namespace text_colour {
constexpr std::uint8_t none = 0;
constexpr std::uint8_t black = 1;
constexpr std::uint8_t shadow = 12;
constexpr std::uint8_t grey = 13;
constexpr std::uint8_t light = 14;
constexpr std::uint8_t white = 15;
}  // namespace text_colour

constexpr int text_size = 16;
constexpr int top_of_text = 3;

// As that of the original's A and B
constexpr std::array<std::string_view, 12> round_button{
    "...wwwwww...",  //
    "..wlsssslw..",  //
    ".wgsggggsgw.",  //
    "wlsggggggslw",  //
    "wsggggggggsw",  //
    "wsggggggggsw",  //
    "wsggggggggsw",  //
    "wsggggggggsw",  //
    "wlsggggggslw",  //
    ".wgsggggsgw.",  //
    "..wlsssslw..",  //
    "...wwwwww...",
};

void draw_round(const TilePicture& picture) {
    constexpr int left = 2;
    const auto colour_of = [](char pixel) {
        return pixel == 'w' ? text_colour::white : pixel == 'l' ? text_colour::light : pixel == 's' ? text_colour::shadow : pixel == 'g' ? text_colour::grey : text_colour::none;
    };
    for (std::size_t y = 0; y < round_button.size(); ++y)
        for (std::size_t x = 0; x < round_button[y].size(); ++x) picture.paint(left + static_cast<int>(x), top_of_text + static_cast<int>(y), colour_of(round_button[y][x]));
}

// A key is light and has a shadow below, a shoulder button is round above
void draw_plate(const TilePicture& picture, Kind kind, std::string_view text) {
    constexpr int height = 12;
    const bool is_large = text.size() == 1;
    const int width = is_large ? menu_letters::width + 6 : small_letters::width_of(text) + 4;
    const int left = (text_size - width) / 2;
    const bool is_key = kind == Kind::key;
    for (int y = 0; y < height; ++y) {
        const int cut = y == 0 || y == height - 1 ? (is_key || y != 0 ? 1 : 3) : !is_key && y < 3 ? 3 - y - (y == 2 ? 1 : 0) : 0;
        for (int x = cut; x < width - cut; ++x) {
            const bool is_edge = y == 0 || y == height - 1 || x == cut || x == width - 1 - cut;
            const bool is_low = y == height - 2;
            picture.paint(left + x, top_of_text + y, is_edge ? text_colour::white : is_low ? text_colour::shadow : is_key ? text_colour::light : text_colour::grey);
        }
    }
    if (is_large)
        write_large(picture, text.front(), left + 3, top_of_text + 2, text_colour::black);
    else
        write_small(picture, text, left + 2, top_of_text + 3, text_colour::black);
}

// --- Beside SELECT and RETURN

// Among the colours of the menus
namespace menu_colour {
constexpr std::uint8_t grey = 2;
constexpr std::uint8_t black = 6;
constexpr std::uint8_t white = 9;
constexpr std::uint8_t yellow = 11;
}  // namespace menu_colour

// The Japanese and the Korean menus have a larger button with a dark edge
constexpr int large_left = 1;
constexpr int large_top = 2;
constexpr std::array<std::string_view, 12> large_button{
    "    ####    ",  //
    "  ##yyyy##  ",  //
    " #yggggggy# ",  //
    " #gggggggg# ",  //
    "#yggggggggy#",  //
    "#gggggggggg#",  //
    "#gggggggggg#",  //
    "#yggggggggy#",  //
    " #gggggggg# ",  //
    " #yggggggy# ",  //
    "  ##yyyy##  ",  //
    "    ####    ",
};

void draw_large_menu_sign(const TilePicture& picture, const engine::ButtonSign& sign) {
    using namespace menu_colour;
    for (std::size_t y = 0; y < large_button.size(); ++y)
        for (std::size_t x = 0; x < large_button[y].size(); ++x)
            if (const char pixel = large_button[y][x]; pixel != ' ')
                picture.paint(large_left + static_cast<int>(x), large_top + static_cast<int>(y), pixel == '#' ? black : pixel == 'y' ? yellow : grey);
    if (const Drawing* const shape = shape_of(sign.kind); shape != nullptr)
        draw(picture, *shape, large_left + 3, large_top + 3, black);
    else if (!sign.text.empty())
        write_large(picture, sign.text.front(), large_left + 4, large_top + 3, black);
}

}  // namespace

void TilePicture::paint(int x, int y, std::uint8_t colour) const {
    constexpr int bytes_of_tile = 32;
    const int tile = y / 8 * tiles_in_row + x / 8;
    std::uint8_t& two_pixels = tiles[static_cast<std::size_t>(tile * bytes_of_tile + y % 8 * 4 + x % 8 / 2)];
    two_pixels = static_cast<std::uint8_t>(x % 2 == 0 ? (two_pixels & 0xf0) | colour : (two_pixels & 0x0f) | colour << 4);
}

std::uint8_t TilePicture::pixel(int x, int y) const {
    constexpr int bytes_of_tile = 32;
    const std::uint8_t two_pixels = tiles[static_cast<std::size_t>((y / 8 * tiles_in_row + x / 8) * bytes_of_tile + y % 8 * 4 + x % 8 / 2)];
    return x % 2 == 0 ? two_pixels & 0x0f : two_pixels >> 4;
}

void draw_menu_sign(const TilePicture& picture, const engine::ButtonSign& sign) {
    using namespace menu_colour;
    if (picture.pixel(large_left, large_top + 5) == black) return draw_large_menu_sign(picture, sign);
    constexpr int left = 1;
    constexpr int top = 3;
    constexpr int width = 7;
    constexpr int height = 8;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int from_corner = std::min(x, width - 1 - x) + std::min(y, height - 1 - y);
            picture.paint(left + x, top + y, from_corner == 0 ? white : from_corner == 1 ? yellow : grey);
        }
    }
    if (sign.kind == Kind::cross || sign.kind == Kind::circle)
        draw(picture, sign.kind == Kind::cross ? small_cross : small_circle, left + 1, top + 1, black);
    else
        write_small(picture, std::string_view(sign.text).substr(0, 1), left + 2, top + 1, black);
}

void draw_text_sign(const TilePicture& picture, const engine::ButtonSign& sign) {
    for (int y = 0; y < text_size; ++y)
        for (int x = 0; x < text_size; ++x) picture.paint(x, y, text_colour::none);
    if (sign.kind == Kind::key || sign.kind == Kind::shoulder) {
        constexpr std::size_t most = 3;
        return draw_plate(picture, sign.kind, std::string_view(sign.text).substr(0, most));
    }
    draw_round(picture);
    if (const Drawing* const shape = shape_of(sign.kind); shape != nullptr)
        draw(picture, *shape, 5, top_of_text + 3, text_colour::black);
    else if (!sign.text.empty())
        write_large(picture, sign.text.front(), 5, top_of_text + 3, text_colour::black);
}

}  // namespace game
