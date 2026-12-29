#include "Game/Things/Props/LevelFronts.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Levels/Level.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int front = static_cast<int>(Layer::front);
constexpr int layer_bit = 1 << front;
constexpr int all_behind = 0x3f & ~layer_bit;
constexpr int side = 32;  // of the map of a background, in cells
constexpr int cell = 8;   // pixels
constexpr int block = 4;  // cells

void only_to_be_there(ThingState& it) {
    it.flags.belongs_to_scene = it.flags.never_stops = true;
    it.flags.stays_when_far = it.flags.hidden = it.flags.is_still = it.flags.goes_through = it.flags.no_hits = it.flags.never_falls = true;
}

void take_front_away(const ScreenTools& tools, Level& level) {
    tools.display.clear_mix();
    tools.display.end_lines();
    level.layer(Layer::front).set_painter(nullptr);
}

}  // namespace

bool WavyFront::enter() {
    constexpr int half = engine::Display::lines / 2;
    set_up();
    for (int i = 0; i < half; ++i) {
        const int height = engine::sine_wave()[static_cast<std::size_t>(i < half / 2 ? i : half - i)] >> 8;
        const auto line = static_cast<std::size_t>(i);
        wave_now()[line] = wave_now()[line + half] = static_cast<std::uint16_t>(height);
    }
    around_.tools().display.fill_lines(engine::Display::LinesOf::next_picture, wave_now());
    around_.tools().display.choose_mixed(layer_bit, all_behind);
    around_.tools().display.set_mix({4, 24});
    start(&WavyFront::wave, 0);
    only_to_be_there(it());
    return true;
}

void WavyFront::leave() {
    take_front_away(around_.tools(), around_.whole_level());
    PlacedThing::leave();
}

void WavyFront::wave() {
    constexpr int steps_for_line = 3;
    Level& level = around_.whole_level();
    engine::Display& display = around_.tools().display;
    if (!level.opening()) {
        level.set_switches(Level::switches_of(Layer::front, Level::own_scroll));
        // Always the same columns: only the waves move it
        level.layer(Layer::front).set_painter([&level, &display] {
            const PictureMap& map = level.map().layer(Layer::front);
            for (int y = 0; y < side; ++y) {
                std::array<std::uint16_t, side> cells{};
                for (int x = 0; x < side; ++x) cells[static_cast<std::size_t>(x)] = map.cell(block + x, level.layer(Layer::front).place().row + y);
                display.show_cells_in(map_of(Layer::front), y, cells);
            }
        });
    }
    if (time_ == 0) {
        display.choose_mixed(layer_bit, all_behind);
        display.let_lines_scroll_x(front);
        std::ranges::rotate_copy(wave_now(), wave_now().begin() + 1, other_wave().begin());
        display.fill_lines(engine::Display::LinesOf::this_picture, other_wave());
        time_ = steps_for_line;
    }
    --time_;
    display.fill_lines(engine::Display::LinesOf::next_picture, wave_now());
    level.scroll(Layer::front).y = around_.camera().y % cell + cell;
    if (!around_.level().flags.no_lines) display.use_lines();
}

bool CloudyFront::enter() {
    set_up();
    only_to_be_there(it());
    if (only_moves_back()) {
        const Point now = around_.whole_level().scroll(Layer::back);
        constexpr int whole = 65536;
        camera_x_ = around_.camera().x;
        back_ = {now.x * whole, now.y};
        start(&CloudyFront::fly_back, 0);
        return true;
    }
    show_front();
    if ((place().flags & begins_to_move) != 0) around_.level_speed() = 1;
    start(&CloudyFront::fly, 0);
    return true;
}

void CloudyFront::leave() {
    if (!only_moves_back()) take_front_away(around_.tools(), around_.whole_level());
    PlacedThing::leave();
}

void CloudyFront::show_front() {
    Level& level = around_.whole_level();
    level.set_switches(Level::switches_of(Layer::front, Level::not_moved));
    if (level.map().layer(Layer::front).empty()) {
        has_front_ = false;
        has_appeared_ = true;
        level.set_switches(Level::switches_of(Layer::front, Level::not_drawn));
        return;
    }
    // Right of the level it begins again
    level.layer(Layer::front).set_painter([&level, &display = around_.tools().display] {
        const PictureMap& map = level.map().layer(Layer::front);
        const int width = level.map().width() * block;
        LevelLayer& layer = level.layer(Layer::front);
        layer.set_place({layer.place().column, level.camera().y() / cell});
        for (int y = 0; y < side; ++y) {
            std::array<std::uint16_t, side> cells{};
            for (int x = 0; x < side; ++x) cells[static_cast<std::size_t>(x)] = map.cell((layer.place().column + x) % width, layer.place().row + y);
            display.show_cells_in(map_of(Layer::front), y, cells);
        }
    });
}

void CloudyFront::appear() {
    constexpr int waits = 4;
    engine::Display& display = around_.tools().display;
    if (time_++ <= waits || display.fade() != 0) return;
    display.choose_mixed(layer_bit, all_behind);
    display.set_mix({17, 3});
    has_appeared_ = true;
}

void CloudyFront::fly() {
    Level& level = around_.whole_level();
    engine::Display& display = around_.tools().display;
    if (!has_appeared_) appear();
    if (!level.opening()) level.set_switches(Level::switches_of(Layer::back, Level::own_scroll | Level::not_moved));
    if (has_front_ && display.fade() == 0) display.choose_mixed(layer_bit, all_behind);
    sky_.step(level, display, around_.level().flags.no_lines ? BandedSky::Lines::kept : BandedSky::Lines::shown);
    if (has_front_ && (!around_.level().flags.stands_still || has_flown_)) fly_front();
}

void CloudyFront::fly_front() {
    has_flown_ = true;
    LevelLayer& layer = around_.whole_level().layer(Layer::front);
    int first = layer.place().column / block;
    if (++cells_ == block) {
        cells_ = 0;
        ++first;
    }
    if (first >= around_.whole_level().map().width()) first -= around_.whole_level().map().width();
    layer.set_place({first * block + cells_, layer.place().row});
}

void CloudyFront::fly_back() {
    constexpr int whole = 65536;
    constexpr int speed = 0x9000;
    Level& level = around_.whole_level();
    const Body::Pair camera = around_.camera();
    if (!level.opening()) level.set_switches(Level::switches_of(Layer::back, Level::own_scroll | Level::not_moved));
    back_.x += (camera.x - camera_x_) * whole - speed;
    back_.y = camera.y * 6 / 5 + 24;
    level.scroll(Layer::back) = {back_.x >> 16, back_.y};
    around_.tools().display.scroll(static_cast<int>(Layer::back), back_.x >> 16, back_.y);
    camera_x_ = camera.x;
}

}  // namespace game
