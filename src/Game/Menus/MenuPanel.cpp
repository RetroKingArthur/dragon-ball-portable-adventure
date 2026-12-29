#include "Game/Menus/MenuPanel.hpp"

#include "Game/Menus/MenuLetters.hpp"
#include "Game/Scenes/PictureTrack.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int tile_side = 8;
constexpr int tile_bytes = 32;
constexpr int palette = 14;

// The panel in the original's picture of the options
constexpr MenuPanel::Box original{52, 56, 136, 80};
constexpr int edge = 12;    // of the frame and its shadow
constexpr int pattern = 4;  // the inside repeats after so many pixels

// Behind the ten colours of the original's picture
constexpr std::uint8_t first_own_colour = 10;
struct Ink {
    std::uint8_t letter;
    std::uint8_t around;
};
constexpr Ink chosen{first_own_colour, first_own_colour + 1};
constexpr Ink other{first_own_colour + 2, first_own_colour + 3};

// Of the original's picture
constexpr std::uint8_t bright_blue = 2, plain_blue = 3, gold = 4, dark_gold = 5, brown = 7, dark_blue = 8, darkest_blue = 9;

constexpr engine::Colour colour(int red, int green, int blue) { return static_cast<engine::Colour>(red >> 3 | (green >> 3) << 5 | (blue >> 3) << 10); }
constexpr std::array own_colours{colour(0xff, 0xff, 0xff), colour(0x52, 0x00, 0x00), colour(0xc6, 0xd6, 0xce), colour(0x42, 0x4a, 0x94)};

int pixel_of(const engine::Picture& picture, int x, int y) {
    const std::uint16_t cell = picture.map[static_cast<std::size_t>(y / tile_side * picture.width + x / tile_side)];
    constexpr int tile_bits = 0x3ff, mirrored = 0x400, upside_down = 0x800;
    const int column = (cell & mirrored) != 0 ? tile_side - 1 - x % tile_side : x % tile_side;
    const int row = (cell & upside_down) != 0 ? tile_side - 1 - y % tile_side : y % tile_side;
    const std::uint8_t two = picture.tiles[static_cast<std::size_t>((cell & tile_bits) * tile_bytes + row * 4 + column / 2)];
    return column % 2 == 0 ? two & 15 : two >> 4;
}

// Where a pixel of the larger panel comes from: the edges stay, the inside repeats
int source_of(int place, int size, int original_size) {
    if (place < edge) return place;
    if (place >= size - edge) return original_size - (size - place);
    return edge + (place - edge) % pattern;
}

}  // namespace

MenuPanel::MenuPanel(const ScreenTools& tools, Box box, Frame frame) : letters_(tools.letters), box_(box), empty_(static_cast<std::size_t>(width * height)) {
    const engine::Json all = tools.assets.table("menus/pictures");
    const TimedPicture what = read_pictures(all["options"]).front();
    const engine::Picture picture = tools.assets.picture(what.look.picture);
    colours_ = what.colours;
    std::ranges::copy(own_colours, colours_.begin() + first_own_colour);
    for (int y = 0; frame == Frame::panel && y < box.height; ++y)
        for (int x = 0; x < box.width; ++x)
            empty_[at(box.x + x, box.y + y)] =
                static_cast<std::uint8_t>(pixel_of(picture, original.x + source_of(x, box.width, original.width), original.y + source_of(y, box.height, original.height)));
    clear();
}

void MenuPanel::clear() { pixels_ = empty_; }

void MenuPanel::write(std::string_view text, int x, int y, Look look) { paint(letters_.ink_of(text), x, y, look); }

void MenuPanel::draw_arrow(Way way, int y) {
    constexpr int rows = 4;
    std::vector<PageLetters::Point> ink;
    for (int row = 0; row < rows; ++row) {
        const int half = way == Way::up ? row : rows - 1 - row;
        for (int x = -half; x <= half; ++x) ink.push_back({x, row});
    }
    paint(ink, width / 2, y, Look::chosen);
}

void MenuPanel::paint(const std::vector<PageLetters::Point>& ink, int x, int y, Look look) {
    const Ink with = look == Look::chosen ? chosen : other;
    const auto dot = [&](int to_x, int to_y, std::uint8_t colour) {
        if (to_x >= 0 && to_x < width && to_y >= 0 && to_y < height) pixels_[at(to_x, to_y)] = colour;
    };
    for (const PageLetters::Point& point : ink)
        for (int row = -1; row <= 1; ++row)
            for (int column = -1; column <= 1; ++column) dot(x + point.x + column, y + point.y + row, with.around);
    for (const PageLetters::Point& point : ink) dot(x + point.x, y + point.y, with.letter);
}

void MenuPanel::draw_button(std::string_view text, Box place, Look look) {
    const bool is_chosen = look == Look::chosen;
    for (int y = 0; y < place.height; ++y)
        for (int x = 0; x < place.width; ++x) {
            const int from_side = std::min(x, place.width - 1 - x), from_end = std::min(y, place.height - 1 - y);
            if (from_side + from_end < 2) continue;  // round corners
            const int depth = from_side + from_end == 2 ? 0 : std::min(from_side, from_end);
            std::uint8_t with = (x / 2 + y / 2) % 2 == 0 ? (is_chosen ? bright_blue : dark_blue) : (is_chosen ? plain_blue : darkest_blue);
            if (depth == 0 || depth == 2) with = brown;
            if (depth == 1) with = is_chosen ? gold : dark_gold;
            pixels_[at(place.x + x, place.y + y)] = with;
        }
    write(text, place.x + (place.width - width_of(text)) / 2, place.y + (place.height - menu_letters::height) / 2, look);
}

void MenuPanel::show(engine::Display& display) const {
    engine::Picture picture;
    picture.width = 32;
    picture.height = height / tile_side;
    picture.tiles.assign(tile_bytes, 0);  // the first one is empty, around the panel
    for (int row = 0; row < picture.height; ++row)
        for (int column = 0; column < picture.width; ++column) {
            const int x = column * tile_side, y = row * tile_side;
            const bool is_inside = x + tile_side > box_.x && x < box_.x + box_.width && y + tile_side > box_.y && y < box_.y + box_.height;
            const std::size_t number = is_inside ? picture.tiles.size() / tile_bytes : 0;
            picture.map.push_back(static_cast<std::uint16_t>(number | palette << 12));
            if (!is_inside) continue;
            for (int line = 0; line < tile_side; ++line)
                for (int two = 0; two < tile_side; two += 2)
                    picture.tiles.push_back(static_cast<std::uint8_t>(pixels_[at(x + two, y + line)] | pixels_[at(x + two + 1, y + line)] << 4));
        }
    picture.colours = colours_;
    display.place(background, {.tiles = 3, .map = 20, .priority = 0});
    display.scroll(background, 0, 0);
    display.show(picture, background, palette);
    display.show_background(background, true);
}

}  // namespace game
