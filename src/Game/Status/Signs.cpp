#include "Game/Status/Signs.hpp"

namespace game {
namespace {

constexpr int background = 0;
constexpr int first_row = 4;  // the place of all signs
constexpr int rows = 8;
constexpr int first_colour = 13 * engine::Picture::row_of_colours;

}  // namespace

Signs::Signs(const ScreenTools& tools) : tools_(tools) {
    constexpr int usual_tile = 0x264;
    constexpr int alert_tile = 0x273;
    const auto look = [&](const char* name, int column, int row, int tile) {
        Look result{tools.assets.picture(std::string("status/") + name), column, row, tile};
        result.picture.move_tiles(tile);
        return result;
    };
    looks_ = {{Sign::ready, look("ready", 5, 6, usual_tile)}, {Sign::go, look("go", 5, 6, usual_tile)}, {Sign::clear, look("area-clear", 5, 6, usual_tile)}, {Sign::time_up, look("time-up", 5, 6, usual_tile)},
              {Sign::go_on, look("go-right", 14, 4, usual_tile)}, {Sign::hits, look("hits", 23, 4, usual_tile)}, {Sign::alert, look("alert", 13, 4, alert_tile)}};
    go_left_ = look("go-left", 0, 4, usual_tile);
}

const Signs::Look& Signs::look_of(Sign sign) const { return sign == Sign::go_on && points_left_ ? go_left_ : looks_.at(sign); }

void Signs::show(Sign sign) {
    if (sign == Sign::hits) {
        if ((shown_ & (words | bit(Sign::alert))) != 0) hide_hits();
    } else if (sign == Sign::alert) {
        if (shown_ != 0) hide_alert();
    } else if (sign == Sign::go_on) {
        if ((shown_ & ~bit(Sign::go_on)) != 0) hide_all();
        forget(Sign::hits);
    } else if (shown_ != 0) {
        hide_all();
    }
    shown_ |= bit(sign);

    constexpr int tile_size = 32;
    const Look& look = look_of(sign);
    if (sign == Sign::clear)
        tools_.palettes.load_background(look.picture.colours, first_colour, engine::Palettes::When::now);
    else if (sign != Sign::hits)
        tools_.palettes.load_background(look.picture.colours, first_colour);
    tools_.display.load_tiles(background, look.picture.tiles, look.first_tile * tile_size);
    tools_.display.show_rows(look.picture, background, 0, look.picture.height, look.column, look.row);
}

void Signs::hide_all() {
    shown_ = 0;
    tools_.display.fill_map(background, 0, first_row, 32, rows, 0);
}

void Signs::hide_hits() {
    shown_ &= bit(Sign::alert);
    tools_.display.fill_map(background, 21, first_row, 9, 7, 0);
}

void Signs::hide_alert() {
    shown_ &= bit(Sign::hits);
    if (!shows(Sign::hits)) return tools_.display.fill_map(background, 0, first_row, 32, rows, 0);
    constexpr int rows_of_hits = 3;
    tools_.display.fill_map(background, 0, first_row, 23, rows_of_hits, 0);
    tools_.display.fill_map(background, 0, first_row + rows_of_hits, 32, 4, 0);
}

void Signs::draw_again() {
    for (const Sign sign : {Sign::go, Sign::ready, Sign::clear, Sign::go_on, Sign::time_up, Sign::hits, Sign::alert})
        if (shows(sign)) show(sign);
}

void Signs::load_colours(engine::Palettes::When when) {
    const auto load = [&](Sign sign) { tools_.palettes.load_background(looks_.at(sign).picture.colours, first_colour, when); };
    if (shows(Sign::alert)) load(Sign::alert);
    if ((shown_ & words) != 0) load(Sign::go);
}

}  // namespace game
