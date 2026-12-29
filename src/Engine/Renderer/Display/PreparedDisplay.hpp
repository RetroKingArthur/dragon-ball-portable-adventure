#pragma once
// The display on which the game draws: what it changes shows with the picture of the next step, except for tiles and maps, which are loaded at once.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Engine/Renderer/Display/LaterWork.hpp"
#include "Engine/Renderer/Display/ScreenSetup.hpp"
#include "Engine/Renderer/Display/ShownPicture.hpp"
#include "Engine/Renderer/Display/WaitingMaps.hpp"
#include "Engine/Renderer/Sprites/TileCopies.hpp"

#include <algorithm>
#include <functional>
#include <utility>

namespace engine {

class PreparedDisplay final : public Display {
public:
    PreparedDisplay(PreparedPicture& prepared, ShownPicture& shown, Palettes& palettes, WaitingMaps& maps, TileCopies& copies, LaterWork& later)
        : prepared_(prepared), shown_(shown), palettes_(palettes), maps_(maps), copies_(copies), later_(later) {}

    // Whether the maps of the screen that draws now go to the picture only at the end of the step
    std::function<bool()> maps_wait = [] { return false; };

    void load_tiles(int background, std::span<const std::uint8_t> tiles, int first) override;
    void show_rows(const Picture& picture, int background, int row, int rows, int to_x, int to_y) override;
    void show_part(const Picture& picture, int background, int column, int row) override;
    void fill_map(int background, int column, int row, int columns, int rows, int cell) override;
    void show_cells(int background, int column, int row, std::span<const std::uint16_t> cells) override;
    void show_cells_in(int map, int row, std::span<const std::uint16_t> cells) override;
    void call_in_blank(std::function<void()> work) override { later_.add(std::move(work)); }
    void forget_calls_in_blank() override { later_.forget_waiting(); }
    void forget_new_calls() override { later_.forget_new(); }
    void begin_with_turned() override;
    void place_turned(int background, Place place, bool anew) override;
    void load_turned_tiles(int background, std::span<const std::uint8_t> tiles, std::span<const Colour> colours) override;
    void show_turned_map(int background, std::span<const std::uint8_t> cells, int) override { let_map_wait(background, 32, cells); }
    void turn(int background, const Turn& turn) override;
    void begin_single_background() override;
    void clear_map(int background) override { shown_.fill(map_of(background), 0, of(background).wide ? 0x1000 : 0x800); }
    void wipe_map(int background) override;
    void wipe_rows(int background, int row, int rows, int columns) override;
    void wipe_first_tile(int background) override { shown_.fill(tiles_of(background), 0, 64); }
    void place(int background, Place place) override;
    void show(const Picture& picture, int background, int palette) override;
    void set_backdrop(int colour) override;
    void scroll(int background, int x, int y) override;
    void scroll_x(int background, int x) override { scroll_of(background).x = static_cast<std::uint16_t>(x); }
    int scroll_x(int background) const override { return static_cast<std::int16_t>(scroll_of(background).x); }
    int scroll_y(int background) const override { return static_cast<std::int16_t>(scroll_of(background).y); }
    void scroll_y(int background, int y) override { scroll_of(background).y = static_cast<std::uint16_t>(y); }
    void clear_colours() override;
    void darken(int sixteenths) override { effect({.kind = Effect::darker, .front = everything}, sixteenths); }
    void end_effect() override { setup().effect = {}; }
    void begin_with_sprites(bool first_background) override;
    void show_background(int background, bool on) override;
    Setting setting() const override { return {setup().shown, setup().backgrounds}; }
    void restore(const Setting& setting) override;
    std::function<void()> keep() override;
    void hide_all() override { setup().shown.layers = 0; }
    void turn_off() override { setup().shown = {}; }
    void show_sprites() override;
    void clear_effects() override;
    void begin_without_effects() override;
    void stop_effect() override { choose({}); }
    void begin_squares(int backgrounds, int size) override;
    void set_squares(int size) override { shown_.set_squares(size); }
    void end_squares(int backgrounds) override;
    void clear_windows() override;
    void open_window(const Window& window) override;
    void close_window() override;
    void show_circle(Circle circle, Window::Seen inside, Window::Seen outside) override;
    void hide_circle() override { setup().shown.windows[0] = false; }
    void show_lines(int top, int bottom, Effects effects) override;
    void open_bars(int height, InBars seen) override;
    void set_bars(int height) override;
    void show_in_bars(InBars seen) override;
    void open_two_windows(int layers_inside) override;
    void move_window(int number, int left, int top, int right, int bottom) override;
    void show_effect_in(const std::array<std::optional<Rectangle>, 2>& where) override;
    void hide_windows() override { setup().shown.windows = {}; }
    void clear_pictures() override { shown_.fill(0, 0, ScreenMemory::backgrounds_size + ScreenMemory::sprites_size); }
    void clear_backgrounds() override { shown_.fill(0, 0, ScreenMemory::backgrounds_size); }
    void clear() override;
    void begin_fade(Shade shade, int sixteenths, int layers, bool keeps_others) override;
    void set_fade(int sixteenths) override { setup().effect.strength = static_cast<std::uint16_t>(sixteenths); }
    int fade() const override { return setup().effect.strength; }
    void forget_shade() override { setup().effect.kind = Effect::none; }
    void begin_mix(int front, int behind, Mix mix, bool keeps_others) override;
    void mix_layers(int front, int behind, Mix mix) override;
    void mix_sprites(int behind, Mix mix) override;
    void choose_mixed(int front, int behind) override { choose({.kind = Effect::mix, .front = byte(front), .behind = byte(behind)}); }
    void clear_mix() override { setup().effect = {}; }
    int turn() const override { return prepared_.lines.current; }
    void fill_lines(LinesOf picture, std::span<const std::uint16_t, lines> places) override;
    void let_lines_scroll_x(int background) override;
    void use_lines() override { prepared_.lines.used = true; }
    void end_lines() override;
    void forget_lines() override { prepared_.lines.used = false; }
    void shade_layers(Shade shade, int layers, int sixteenths) override { effect({.kind = kind_of(shade), .front = byte(layers)}, sixteenths); }
    void shade(Shade shade, int layers, int sixteenths) override;
    void shade_and_mix_sprites(Shade shade, int layers, int sixteenths, int behind, Mix mix) override;
    void end_shade() override;
    void let_effects_everywhere() override;
    void set_mix(Mix mix) override;
    void set_mix_by_line(std::span<const Mix, lines> mixes) override;
    void scroll_x_by_line(int background, std::span<const std::uint16_t, lines> places) override;

private:
    using Effect = ScreenSetup::Effect;
    using Moves = LineValues::Moves;
    static constexpr std::uint8_t all_layers = ScreenSetup::all_backgrounds | ScreenSetup::sprites;
    static constexpr std::uint8_t seen_everywhere = all_layers | ScreenSetup::effects;
    static constexpr ScreenSetup::Window whole_screen{.left = 0, .right = 240, .top = 0, .bottom = 248};

    static std::uint8_t byte(int value) { return static_cast<std::uint8_t>(value); }
    // The original puts two numbers into one word, and what does not fit into the lower one changes the upper one. So a window that ends left of the screen
    // begins at 255: it is empty.
    static std::uint8_t above(int upper, int lower) { return byte(upper | lower >> 8); }
    static std::uint8_t kind_of(Shade shade) { return shade == Shade::white ? Effect::brighter : Effect::darker; }
    ScreenSetup::Background& of(int background) const { return setup().backgrounds[static_cast<std::size_t>(background)]; }
    ScreenSetup::Scroll& scroll_of(int background) const { return setup().scrolls[static_cast<std::size_t>(background)]; }
    void show_map(const Picture& picture, int background);
    void let_map_wait(int background, int width, std::span<const std::uint8_t> bytes);
    std::uint32_t map_of(int background) const { return of(background).map * ScreenMemory::map_size; }
    std::uint32_t tiles_of(int background) const { return of(background).tiles * ScreenMemory::tiles_size; }
    std::uint32_t cell_of(int background, int column, int row) const { return map_of(background) + static_cast<std::uint32_t>(row * 64 + column * 2); }
    // The second one becomes empty
    void set_windows(ScreenSetup::Window first, std::uint8_t outside);
    void clear_later(int background, AreaToClear area);
    // Which effect and where; how strong it is stays
    void choose(const Effect& what);
    void effect(Effect what, int strength);
    // Inside of a window over the whole screen
    void begin_effect(const Effect& what, bool keeps_others);

    ScreenSetup& setup() const { return prepared_.setup; }

    PreparedPicture& prepared_;
    ShownPicture& shown_;
    Palettes& palettes_;
    WaitingMaps& maps_;
    TileCopies& copies_;
    LaterWork& later_;
};

}  // namespace engine
