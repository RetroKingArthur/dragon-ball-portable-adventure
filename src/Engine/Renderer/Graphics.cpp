#include "Engine/Renderer/Graphics.hpp"

#include <algorithm>

namespace engine {

void Graphics::reset() {
    shown_.reset();
    sprites_.begin_anew();
    prepared_ = {};
    for (ScreenSetup::Turned& turned : prepared_.setup.turned) turned = {.x_by_pixel = 0x100, .y_by_line = 0x100};
    later_ = {};
    copies_.clear();
    maps_ = {};
}

void Graphics::begin_lines() {
    shown_.end_lines();
    LineValues& lines = prepared_.lines;
    if (!lines.used)
        lines.moves = LineValues::Moves::nothing;
    else
        shown_.begin_lines(lines);
}

void Graphics::show_step(SpriteList::Pause pause) {
    const LineValues& lines = prepared_.lines;
    shown_.show(prepared_.setup);
    show_colours();
    if (lines.used) shown_.take_line_value(lines.moves, lines.background, lines.tables[lines.current].front());
    sprites_.finish(pause);
    shown_.show_sprites(sprites_);
    later_.run();
    copy_waiting_tiles();
    clear_map_areas();
    maps_.copy(prepared_.setup, shown_);
}

void Graphics::show_colours() {
    if (prepared_.new_background_colours) shown_.load_colours(prepared_.background_colours, 0);
    if (prepared_.new_sprite_colours) shown_.load_colours(prepared_.sprite_colours, 256);
    prepared_.new_background_colours = prepared_.new_sprite_colours = false;
}

void Graphics::begin_step() {
    LineValues& lines = prepared_.lines;
    lines.shown = lines.current;
    lines.current = lines.current == 0 ? 1 : 0;
    lines.used = false;
    sprites_.clear();
    later_.forget_new();
}

// Each background can have a rectangle of its map cleared; of a turned one only the left half of it, as in the original
void Graphics::clear_map_areas() {
    for (std::size_t number = 0; number < 4; ++number) {
        AreaToClear& area = prepared_.areas_to_clear[number];
        if (area.top == area.bottom && area.left == area.right) continue;
        const std::uint32_t value = prepared_.clear_values[number];
        const ScreenSetup::Background& background = prepared_.setup.backgrounds[number];
        const bool turned = prepared_.setup.turns(static_cast<int>(number));
        const std::uint32_t cell = turned ? 1 : 2;
        const auto row = static_cast<std::uint32_t>(turned ? background.turned_side() : background.high ? 128 : 64);  // in bytes
        const std::uint32_t map = background.map * ScreenMemory::map_size + area.left * cell;
        const auto fill = static_cast<std::uint16_t>(turned ? value * 0x101 : value);
        if ((turned ? area.bottom : area.right) == AreaToClear::to_the_end)
            shown_.fill(map + area.top * row, fill, (area.bottom - area.top) * row);
        else
            for (std::uint32_t y = area.top; y <= area.bottom; ++y)
                shown_.fill(map + y * row, fill, turned ? (area.right - area.left + 1u) / 2 : (area.right - area.left + 1u) * 2);
        area = {};
    }
}

void Graphics::copy_waiting_tiles() {
    copies_.run([this](const TileCopies::Copy& copy) {
        constexpr std::uint32_t at_once = 0x400;
        const auto size = static_cast<std::uint32_t>(copy.from.size());
        for (std::uint32_t done = 0; done < size; done += at_once) shown_.load(copy.from.subspan(done, std::min(at_once, size - done)), copy.to + done);
    });
}

void Graphics::forget_waiting_tiles() {
    copies_.clear();
}

}  // namespace engine
