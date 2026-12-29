#pragma once
// What a screen of the game draws on: backgrounds, their colours, and effects over the whole picture.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Display/ScreenSetup.hpp"
#include "Engine/Renderer/Pictures/Picture.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>

namespace engine {

class Display {
public:
    virtual ~Display() = default;

    // Tiles of a picture that is shown bit by bit; `first`: of its bytes
    virtual void load_tiles(int background, std::span<const std::uint8_t> tiles, int first) = 0;
    // So many rows of a picture's map, from `row` on, to a place in the background's map
    virtual void show_rows(const Picture& picture, int background, int row, int rows, int to_x, int to_y) = 0;

    // For pictures that are larger than the screen: fills the background from this cell on, with a row and a column more than are seen, because it is
    // scrolled by up to seven pixels. Right of the picture comes its left edge again.
    static constexpr int columns_of_part = 31;
    static constexpr int rows_of_part = 21;
    virtual void show_part(const Picture& picture, int background, int column, int row) = 0;
    virtual void fill_map(int background, int column, int row, int columns, int rows, int cell) = 0;
    // Cells in one row of the background's map, each with tile and palette as in a picture's map
    virtual void show_cells(int background, int column, int row, std::span<const std::uint16_t> cells) = 0;
    // The same in one of the 32 maps, whether a background shows it or not
    virtual void show_cells_in(int map, int row, std::span<const std::uint16_t> cells) = 0;
    // Runs once while the picture of the next step is prepared: for changes of the maps that have to fit to that picture's scroll
    virtual void call_in_blank(std::function<void()> work) = 0;
    // What others have asked for does not happen any more
    virtual void forget_calls_in_blank() = 0;
    // Neither does what was asked for in this step
    virtual void forget_new_calls() = 0;

    // Where a background has its tiles (0 to 3) and its map (0 to 31) in the picture memory, and what is in front (0 before 3)
    struct Place {
        int tiles = 0;
        int map = 0;
        int priority = 0;
        bool wide = false;  // 64 tiles instead of 32, before it repeats
        bool high = false;
    };

    // A background that can be turned: a map of 32 x 32 bytes, tiles with a byte for each pixel, 256 colours. Only the third one here.
    // Sprites and the first two backgrounds are seen with it.
    virtual void begin_with_turned() = 0;
    // `anew`: its first tile becomes empty
    virtual void place_turned(int background, Place place, bool anew) = 0;
    // Tiles, colours and map come when the picture of the next step is prepared
    virtual void load_turned_tiles(int background, std::span<const std::uint8_t> tiles, std::span<const Colour> colours) = 0;
    virtual void show_turned_map(int background, std::span<const std::uint8_t> cells, int rows) = 0;
    // In 1/256: how far the picture goes on with each pixel and each line, and what is in the upper left corner
    struct Turn {
        int x_by_pixel = 256;
        int x_by_line = 0;
        int y_by_pixel = 0;
        int y_by_line = 256;
        int x = 0;
        int y = 0;
    };
    virtual void turn(int background, const Turn& turn) = 0;

    // Black, without pictures, tiles and colours; from now on only the first background is seen
    virtual void begin_single_background() = 0;

    virtual void clear_map(int background) = 0;
    // The map at the end of this step, and at once the first tile, which an empty map shows
    virtual void wipe_map(int background) = 0;
    virtual void wipe_first_tile(int background) = 0;
    // Some rows of the map, at the end of this step. `columns`: from the left edge
    virtual void wipe_rows(int background, int row, int rows, int columns = columns_of_screen) = 0;
    static constexpr int columns_of_screen = 32;
    virtual void place(int background, Place place) = 0;
    // `palette`: the first of the 16 palettes that its colours go to
    virtual void show(const Picture& picture, int background, int palette) = 0;
    static constexpr int lines = 160;
    // The colour behind everything
    virtual void set_backdrop(int colour) = 0;
    void set_backdrop_black() { set_backdrop(0); }
    virtual void scroll(int background, int x, int y) = 0;
    virtual void scroll_x(int background, int x) = 0;
    virtual void scroll_y(int background, int y) = 0;
    virtual int scroll_x(int background) const = 0;
    virtual int scroll_y(int background) const = 0;
    virtual void clear_colours() = 0;

    static constexpr int black = 16;
    virtual void darken(int sixteenths) = 0;
    virtual void end_effect() = 0;
    virtual void clear_windows() = 0;
    // Other layers are seen inside of a rectangle than around it. `effects`: whether they are mixed there
    struct Window {
        struct Seen {
            int layers = 0x1f;  // the backgrounds are the lowest four bits, then come the sprites
            bool effects = true;
        };
        int left = 0;
        int top = 0;
        int right = 0;
        int bottom = 0;
        Seen inside;
        Seen outside;
    };
    virtual void open_window(const Window& window) = 0;
    virtual void close_window() = 0;
    // A round one, only for this step, and what is seen without it again
    struct Circle {
        int x = 0;
        int y = 0;
        int radius = 0;
    };
    virtual void show_circle(Circle circle, Window::Seen inside, Window::Seen outside) = 0;
    virtual void hide_circle() = 0;
    // Above `top` and from `bottom` on nothing is seen. `effects`: where the picture is made brighter or darker, maybe outside of these lines too
    enum class Effects : std::uint8_t { nowhere, inside, everywhere };
    virtual void show_lines(int top, int bottom, Effects effects) = 0;
    // Bars of so many lines above and below the picture, in front of everything but what is seen in them. The first background is the box of a text.
    enum class InBars : std::uint8_t { nothing, box, box_and_sprites, box_and_effects };
    virtual void open_bars(int height, InBars seen) = 0;
    virtual void set_bars(int height) = 0;
    virtual void show_in_bars(InBars seen) = 0;
    // Two rectangles in which only these layers are seen. They have no size until they are moved.
    virtual void open_two_windows(int layers_inside) = 0;
    virtual void move_window(int number, int left, int top, int right, int bottom) = 0;
    // Two rectangles, or one of them, in which alone the effect works
    struct Rectangle {
        int left = 0;
        int top = 0;
        int right = 0;
        int bottom = 0;
    };
    virtual void show_effect_in(const std::array<std::optional<Rectangle>, 2>& where) = 0;
    // Their places stay for the next ones
    virtual void hide_windows() = 0;
    // Inside and outside of all windows
    virtual void let_effects_everywhere() = 0;
    // The mixed layers and windows go; how bright a fade was stays for the next one
    virtual void clear_effects() = 0;
    // The same for a step in which effects can work everywhere
    virtual void begin_without_effects() = 0;
    // The picture is seen again without the effect; how strong it was stays for the next one
    virtual void stop_effect() = 0;
    // These backgrounds are seen in squares of so many pixels, 1 to 16
    virtual void begin_squares(int backgrounds, int size) = 0;
    virtual void set_squares(int size) = 0;
    virtual void end_squares(int backgrounds) = 0;

    // What is on, and the places of the backgrounds: for a screen that comes in between
    struct Setting {
        ScreenSetup::Shown shown;
        std::array<ScreenSetup::Background, 4> places;
    };
    virtual Setting setting() const = 0;
    virtual void restore(const Setting& setting) = 0;
    // The same with everything that is seen, except the tiles of sprites. The answer brings it back.
    virtual std::function<void()> keep() = 0;

    // Every background and the sprites are off
    virtual void hide_all() = 0;
    // The same, and everything about how they are shown is as at the start
    virtual void turn_off() = 0;
    // Sprites, and the first background if it is wanted; the others are off until they are shown
    virtual void begin_with_sprites(bool first_background) = 0;
    virtual void show_background(int background, bool on) = 0;
    virtual void show_sprites() = 0;
    // Empty tiles and maps
    virtual void clear_pictures() = 0;
    // The same, but the tiles of sprites stay
    virtual void clear_backgrounds() = 0;
    // The same, and all colours that are shown now become black
    virtual void clear() = 0;

    // Everything on the screen is mixed with one colour, see Engine/Renderer/Fades/Fade.hpp
    enum class Shade : std::uint8_t { black, white };
    static constexpr int full = 16;
    static constexpr int everything = 0x3f;  // the backgrounds are the lowest four bits
    // `keeps_others`: what the effects before this one work on is still changed
    virtual void begin_fade(Shade shade, int sixteenths, int layers = everything, bool keeps_others = false) = 0;
    virtual void set_fade(int sixteenths) = 0;
    // Whether it was black or white, so that another one can begin that keeps the rest
    virtual void forget_shade() = 0;
    virtual int fade() const = 0;

    // Some layers are mixed with those behind them: how much of each, in sixteenths
    struct Mix {
        int front = 0;
        int behind = 0;
    };
    virtual void begin_mix(int front, int behind, Mix mix, bool keeps_others = false) = 0;
    virtual void set_mix(Mix mix) = 0;
    // Only which ones: how much of each, and how dark the picture is, stays
    virtual void choose_mixed(int front, int behind) = 0;
    // Nothing is mixed, darker or brighter
    virtual void clear_mix() = 0;
    // Only these layers, with no window around them
    virtual void mix_layers(int front, int behind, Mix mix) = 0;
    // Only the sprites that are see-through, with what is behind them
    virtual void mix_sprites(int behind, Mix mix) = 0;
    virtual void shade_layers(Shade shade, int layers, int sixteenths) = 0;
    // The same, but the mix stays for the next effect
    virtual void shade(Shade shade, int layers, int sixteenths) = 0;
    // The same, and the sprites that are see-through are mixed with what is behind them
    virtual void shade_and_mix_sprites(Shade shade, int layers, int sixteenths, int behind, Mix mix) = 0;
    virtual void end_shade() = 0;
    // Another one for each line, only for this step
    virtual void scroll_x_by_line(int background, std::span<const std::uint16_t, lines> places) = 0;
    // Without showing them, or for the picture that is on the screen at this moment
    enum class LinesOf : bool { next_picture, this_picture };
    virtual void fill_lines(LinesOf picture, std::span<const std::uint16_t, lines> places) = 0;
    // What these lines move from now on, and that they do so in the next picture too: together the same as scroll_x_by_line
    virtual void let_lines_scroll_x(int background) = 0;
    virtual void use_lines() = 0;
    virtual void end_lines() = 0;
    // What was asked for in this step does not happen
    virtual void forget_lines() = 0;
    // 0 and 1 in turn, with every step of the program, also while the game is paused
    virtual int turn() const = 0;
    virtual void set_mix_by_line(std::span<const Mix, lines> mixes) = 0;
};

}  // namespace engine
