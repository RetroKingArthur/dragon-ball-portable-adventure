#include "Game/Menus/PageLetters.hpp"

#include "Game/Menus/MenuLetters.hpp"

#include <algorithm>

namespace game {
namespace {

// Above a capital or below it; the first row belongs to y
struct Mark {
    int y;
    std::array<std::string_view, 2> rows;
};
constexpr Mark acute{-3, {"...#.", "..#.."}};
constexpr Mark grave{-3, {".#...", "..#.."}};
constexpr Mark circumflex{-3, {"..#..", ".#.#."}};
constexpr Mark tilde{-3, {".##.#", "#.##."}};
constexpr Mark two_dots{-2, {".#.#.", "....."}};
constexpr Mark cedilla{7, {"..#..", ".#..."}};

struct Accented {
    std::string_view letter;
    char capital;
    const Mark& mark;
};
constexpr std::array accented{
    Accented{"À", 'A', grave},      Accented{"Á", 'A', acute}, Accented{"Ä", 'A', two_dots}, Accented{"Ç", 'C', cedilla}, Accented{"È", 'E', grave}, Accented{"É", 'E', acute},
    Accented{"Ê", 'E', circumflex}, Accented{"Ì", 'I', grave}, Accented{"Í", 'I', acute},    Accented{"Ñ", 'N', tilde},   Accented{"Ó", 'O', acute}, Accented{"Ô", 'O', circumflex},
    Accented{"Ö", 'O', two_dots},   Accented{"Ù", 'U', grave}, Accented{"Ú", 'U', acute},    Accented{"Ü", 'U', two_dots},
};

// The names of the languages have to be there whatever is spoken, and two of these the original's texts do not have at all
struct Large {
    std::string_view letter;
    std::array<std::string_view, 11> rows;
};
constexpr int above_capitals = 2;  // rows of the large letters
constexpr std::array large_ones{
    Large{"日", {"#########", "#.......#", "#.......#", "#.......#", "#.......#", "#########", "#.......#", "#.......#", "#.......#", "#.......#", "#########"}},
    Large{"本", {".....#.....", ".....#.....", "###########", "....###....", "...#.#.#...", "..#..#..#..", ".#...#...#.", "#....#....#", "...#####...", ".....#.....", ".....#....."}},
    Large{"語", {".###..#####", "........#..", "#####.####.", ".......#.#.", ".###..#####", "...........", ".###..#####", "......#...#", ".###..#...#", ".#.#..#...#", ".###..#####"}},
    Large{"한", {"..##...#..", "######.#..", "..##...#..", ".#..#..###", ".#..#..#..", "..##...#..", ".......#..", "..#.......", "..#.......", "..#.......", "..#######."}},
    Large{"국", {".#########.", ".........#.", ".........#.", ".........#.", "...........", "###########", ".....#.....", ".....#.....", ".#########.", ".........#.", ".........#."}},
    Large{"어", {"........#", "..###...#", ".#...#..#", "#.....#.#", "#.....#.#", "#.....###", "#.....#.#", "#.....#.#", ".#...#..#", "..###...#", "........#"}},
    Large{"언", {"..###...#", ".#...#..#", ".#...#..#", ".#...####", ".#...#..#", "..###...#", "........#", ".#.......", ".#.......", ".#.......", ".########"}},
};

template <class Rows>
void add(std::vector<PageLetters::Point>& ink, const Rows& rows, int top) {
    for (std::size_t y = 0; y < rows.size(); ++y)
        for (std::size_t x = 0; x < rows[y].size(); ++x)
            if (rows[y][x] == '#') ink.push_back({static_cast<int>(x), top + static_cast<int>(y)});
}

std::vector<PageLetters::Point> capital(char letter) {
    std::vector<PageLetters::Point> ink;
    for (int y = 0; y < menu_letters::height; ++y)
        for (int x = 0; x < menu_letters::width; ++x)
            if (menu_letters::is_ink(letter, x, y)) ink.push_back({x, y});
    return ink;
}

}  // namespace

PageLetters::Glyph PageLetters::glyph(std::string_view letter) const {
    constexpr int between = menu_letters::step - menu_letters::width;
    if (letter.size() == 1) return {menu_letters::width, between, capital(letter.front())};
    if (const auto found = std::ranges::find(accented, letter, &Accented::letter); found != accented.end()) {
        Glyph result{menu_letters::width, between, capital(found->capital)};
        add(result.ink, found->mark.rows, found->mark.y);
        return result;
    }
    if (letter == "¿") {  // the other one upside down
        Glyph result{menu_letters::width, between, capital('?')};
        for (Point& point : result.ink) point = {menu_letters::width - 1 - point.x, menu_letters::height - 1 - point.y};
        return result;
    }
    if (const auto found = std::ranges::find(large_ones, letter, &Large::letter); found != large_ones.end()) {
        Glyph result{static_cast<int>(found->rows[0].size()), 2, {}};
        add(result.ink, found->rows, -above_capitals);
        return result;
    }
    const Letter* const known = books_.find(std::string(letter));
    return known == nullptr ? Glyph{menu_letters::width, between, {}} : from_texts(*known);
}

// Without its white edge and without free columns
PageLetters::Glyph PageLetters::from_texts(const Letter& letter) const {
    constexpr int side = 16;
    constexpr int first_row = 3;  // of most of them
    constexpr std::uint8_t black = 1;
    Glyph result{0, 2, {}};
    const engine::SpriteData::Look look = sprites_.first_look(letter.animation);
    const auto tiles = sprites_.drawing(letter.animation.number, look.drawing);
    const int down = side / 2 - sprites_.frame(letter.animation.number, look.frame).middle_y;  // a dash is only as high as one tile
    int left = side;
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x) {
            const auto place = static_cast<std::size_t>((y / 8 * 2 + x / 8) * 32 + y % 8 * 4 + x % 8 / 2);
            if (place >= tiles.size() || (x % 2 == 0 ? tiles[place] & 15 : tiles[place] >> 4) != black) continue;
            result.ink.push_back({x, y + down - first_row - above_capitals});
            left = std::min(left, x);
            result.width = std::max(result.width, x + 1);
        }
    for (Point& point : result.ink) point.x -= left;
    result.width -= left;
    return result;
}

int PageLetters::width_of(std::string_view text) const {
    int width = 0;
    int to_next = 0;
    while (!text.empty()) {
        const std::string_view letter = TextBooks::first_letter(text);
        text.remove_prefix(letter.size());
        const Glyph next = glyph(letter);
        width += to_next + next.width;
        to_next = next.to_next;
    }
    return width;
}

std::vector<PageLetters::Point> PageLetters::ink_of(std::string_view text) const {
    std::vector<Point> ink;
    int x = 0;
    while (!text.empty()) {
        const std::string_view letter = TextBooks::first_letter(text);
        text.remove_prefix(letter.size());
        const Glyph next = glyph(letter);
        for (const Point& point : next.ink) ink.push_back({x + point.x, point.y});
        x += next.width + next.to_next;
    }
    return ink;
}

}  // namespace game
