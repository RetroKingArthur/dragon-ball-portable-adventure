#include "Game/Levels/Level.hpp"

#include <algorithm>

#include "Game/Levels/Motions.hpp"

namespace game {
namespace {

constexpr int numbers_background = 0;
constexpr int part_size = 0x2000;       // bytes of tiles
constexpr int near_tiles = part_size;   // the front and the middle share theirs; before them lies the end of the back's
constexpr int near_colours = 96;
constexpr int around = 16;  // pixels at the edges of a level that nobody reaches

}  // namespace

void Level::set_up_backgrounds() {
    display_.begin_with_sprites(false);
    display_.show_background(static_cast<int>(Layer::middle), true);
    display_.show_background(static_cast<int>(Layer::back), true);
    display_.place(numbers_background, {.tiles = 2, .map = 28, .priority = 0});
    display_.place(static_cast<int>(Layer::front), {.tiles = 1, .map = map_of(Layer::front), .priority = 1});
    display_.place(static_cast<int>(Layer::middle), {.tiles = 1, .map = map_of(Layer::middle), .priority = 2});
    display_.place(static_cast<int>(Layer::back), {.tiles = 0, .map = map_of(Layer::back), .priority = 3});
    for (int background = 0; background < 4; ++background) display_.scroll(background, 0, 0);
}

void Level::clear() {
    display_.clear_backgrounds();
    map_ = {};
    switches_ = 0;
    layers_ = {LevelLayer{Layer::front}, LevelLayer{Layer::middle}, LevelLayer{Layer::back}};
    scroll_ = {};
    camera_.shift() = {};
}

void Level::load(int number) { use(LevelMap(assets_, number)); }

void Level::use(LevelMap map) {
    map_ = std::move(map);
    movement_limits_.begin({around, around, width() - around, height() - around});
    motions_.limits_begin(movement_limits_);
    set_switches(map_.switches());
    if (!map_.layer(Layer::front).empty()) display_.show_background(static_cast<int>(Layer::front), true);
}

void Level::free() {
    motions_.limits_end(movement_limits_);
    motions_.limits_end(camera_limits_);
    motions_.end_all();
}

void Level::load_part(int part) {
    constexpr int parts_of_half = parts / 2;
    constexpr std::array near_order{0, 2, 1};
    const bool near = part < parts_of_half;
    const LayerLook& look = near ? map_.near() : map_.far();
    const Layer layer = near ? Layer::middle : Layer::back;
    const int first_tile = near ? near_tiles : 0;
    const int step = part % parts_of_half;
    const bool loaded = !is_set(not_loaded, layer);
    if (step < engine::Assets::tile_parts) {
        const int number = near ? near_order[static_cast<std::size_t>(step)] : step;
        if (loaded) display_.load_tiles(static_cast<int>(layer), assets_.level_tiles(look.tiles, number), first_tile + number * part_size);
        return;
    }
    if (loaded) load_look(look, layer, first_tile, near ? near_colours : 0);
    if (near) start_layer(Layer::front);
    start_layer(layer);
}

void Level::load_look(const LayerLook& look, Layer layer, int first_tile, int first_colour) {
    for (const engine::TileCycle& cycle : look.moving_tiles)
        motions_.run(LevelMotions::Kind::tiles, std::make_unique<TileMotion>(display_, cycle, static_cast<int>(layer), first_tile));
    palettes_.load_background(look.colours, first_colour);
    if (layer == Layer::back) display_.set_backdrop_black();
    for (const engine::ColourCycle& cycle : look.colour_cycles) motions_.run(LevelMotions::Kind::colours, std::make_unique<ColourMotion>(palettes_, cycle));
}

void Level::start_layer(Layer which) {
    const Point at = camera_for(which);
    if (!is_set(not_moved, which)) layer(which).start(at.x, at.y);
}

Area Level::space_for(Freedom freedom) const {
    constexpr int outside = 64;
    constexpr int border = 12;
    const auto smaller = [](const Area& area, int by) { return Area{area.left + by, area.top + by, area.right - by, area.bottom - by}; };
    const Area& now = movement_limits_.now();
    if (freedom == Freedom::boss) return smaller(now, 8);
    if (freedom == Freedom::usual) return smaller(now, 4);
    // A right edge outside of the left one of the level counts as beyond the right one
    const auto highest = [](int value, int most) { return static_cast<unsigned>(value) >= static_cast<unsigned>(most) ? most : value; };
    const Area wide{std::max(now.left - outside, border), std::max(now.top - outside, border), highest(now.right + outside, width() - border),
                    highest(now.bottom + outside, height() - border)};
    return freedom == Freedom::enemy ? smaller(wide, 4) : wide;
}

Area Level::around_screen(const Area& beside) const {
    return {camera_.x() + beside.left, camera_.y() + beside.top, camera_.x() + beside.right + Camera::screen_width, camera_.y() + beside.bottom + Camera::screen_height};
}

Point Level::camera_for(Layer layer) const {
    constexpr int one = 256;
    if (layer != Layer::back) return {camera_.x(), camera_.y()};
    return {camera_.x() * map_.back_speed_x() / one, camera_.y() * map_.back_speed_y() / one};
}

void Level::start_camera(Point follows, Point centre) {
    constexpr int below = 144;
    camera_.start(follows, centre, {width(), height()});
    for (const Layer layer : all_layers) scroll_layer(layer);
    camera_limits_.begin({around, around, width() - around, height() - below});
    motions_.limits_begin(camera_limits_);
}

void Level::follow(Point point) {
    if (loading_) return;
    camera_.follow(point, camera_limits_.now());
    for (const Layer which : all_layers) {
        const Point at = camera_for(which);
        if (!is_set(not_moved, which)) layer(which).move(at.x, at.y);
        scroll_layer(which);
    }
}

void Level::scroll_layer(Layer layer) {
    // The map in the background moves by whole tiles, the rest is up to the background. It is never seen right at its edge.
    constexpr int tile = 8;
    constexpr Point inside{4, 8};
    Point place = scroll(layer);
    if (!is_set(own_scroll, layer)) {
        const Point at = camera_for(layer);
        place.x += inside.x + at.x % tile;
        place.y += inside.y + at.y % tile;
    }
    display_.scroll(static_cast<int>(layer), place.x, place.y);
}

void Level::scroll_free_layers() {
    for (const Layer layer : all_layers)
        if (is_set(own_scroll, layer)) scroll_layer(layer);
}

void Level::draw() const {
    if (loading_) return;
    for (const Layer which : all_layers)
        if (!is_set(not_drawn, which)) layers_[static_cast<std::size_t>(which) - 1].draw(display_, map_.layer(which));
}

void Level::show_layers() {
    display_.hide_all();
    display_.show_sprites();
    for (const Layer layer : all_layers)
        if (!map_.layer(layer).empty()) display_.show_background(static_cast<int>(layer), true);
}

}  // namespace game
