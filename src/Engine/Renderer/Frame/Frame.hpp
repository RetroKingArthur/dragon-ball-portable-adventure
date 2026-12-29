#pragma once
// What the game wants to see on the screen, said without a word about how it is drawn. A renderer turns it into pixels.
//
// The picture is made of up to four backgrounds and a list of sprites. All of them take their colours from two palettes (one for the
// backgrounds, one for the sprites) and their shapes from squares of 8 x 8 pixels ("tiles").
#include <array>
#include <cstdint>
#include <span>

namespace renderers {

inline constexpr int screen_width = 240;
inline constexpr int screen_height = 160;

// Red in the lowest five bits, then green, then blue.
using Colour = std::uint16_t;

enum class TileDepth {
    sixteen_colours,  // 32 bytes for a tile, each pair of pixels in a byte, the left one in the low half
    all_colours,      // 64 bytes for a tile
};

// Which layers something applies to.
struct Layers {
    static constexpr unsigned sprites = 1u << 4;
    static constexpr unsigned backdrop = 1u << 5;
    static constexpr unsigned all = 0x3f;  // bits 0 to 3: the backgrounds
};

// Maps a pixel of the screen to a pixel of a picture: x and y of the screen's left edge and the step for each pixel, in 1/256.
struct Turn {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t step_x = 256;
    std::int32_t step_y = 0;
};

struct Background {
    enum class Kind {
        tiles,   // cells of 16 bits: tile (10 bits), mirrored, upside down, palette (4 bits); the map lies in blocks of 32 x 32 cells
        turned,  // cells of 8 bits, always 256 colours, moved by `turn`
    };

    bool visible = false;
    Kind kind = Kind::tiles;
    TileDepth depth = TileDepth::sixteen_colours;
    int priority = 0;  // 0 is in front
    bool mosaic = false;
    bool repeats = true;  // only for `turned`: goes on behind its edges
    int width = 32;       // in cells
    int height = 32;
    int scroll_x = 0;
    int scroll_y = 0;
    Turn turn;
    std::span<const std::uint8_t> tiles;
    std::span<const std::uint8_t> map;
};

struct Sprite {
    enum class Kind { normal, see_through, window };

    Kind kind = Kind::normal;
    int x = 0;  // of the area it is drawn in
    int y = 0;
    int width = 8;
    int height = 8;
    int priority = 0;
    int tile = 0;
    int palette = 0;
    TileDepth depth = TileDepth::sixteen_colours;
    bool mirrored = false;
    bool upside_down = false;
    bool mosaic = false;
    bool turned = false;
    bool double_area = false;  // the area is twice as wide and high, so that a turned sprite is not cut off
    std::array<std::int16_t, 4> matrix{256, 0, 0, 256};
};

// A rectangle in which only some layers are seen. A right edge that lies before the left one goes around the screen.
struct Window {
    bool active = false;
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
    unsigned layers = Layers::all;
    bool effects = true;
};

struct Blending {
    enum class Kind { none, mix, brighter, darker };

    Kind kind = Kind::none;
    unsigned above = 0;  // layers that change
    unsigned below = 0;  // layers that show through (only for `mix`)
    int above_part = 0;  // in sixteenths
    int below_part = 0;
    int strength = 0;
};

struct Frame {
    bool blank = false;  // a white screen
    bool sprites_visible = false;
    bool sprite_tiles_in_rows = false;  // the tiles of a sprite lie one after the other; otherwise in a sheet of 32 tiles width
    std::array<Background, 4> backgrounds;
    std::span<const Sprite> sprites;  // the first one is in front
    std::span<const std::uint8_t> sprite_tiles;
    std::span<const Colour> background_colours;  // 256; the first one is the backdrop
    std::span<const Colour> sprite_colours;      // 256
    std::array<Window, 2> windows;
    bool sprite_window = false;  // sprites of the kind `window` cut out an area
    unsigned sprite_window_layers = Layers::all;
    bool sprite_window_effects = true;
    unsigned outside_layers = Layers::all;  // where no window is
    bool outside_effects = true;
    int background_mosaic_x = 1;
    int background_mosaic_y = 1;
    int sprite_mosaic_x = 1;
    int sprite_mosaic_y = 1;
    Blending blending;
};

// Where all tiles and maps lie, and which of them have changed. Who keeps something made of them asks here, and clears the marks afterwards.
struct PictureMemory {
    static constexpr std::size_t part = 32;  // bytes, one mark for each

    std::span<const std::uint8_t> bytes;
    std::span<std::uint32_t> changed;

    bool has_changed(std::size_t number) const { return number / 32 < changed.size() && (changed[number / 32] >> (number % 32) & 1) != 0; }
    // From the 32 marks around the first one to those around the last
    bool any_changed(std::size_t first, std::size_t end) const {
        for (std::size_t word = first / 32; word < changed.size() && word * 32 < end; ++word)
            if (changed[word] != 0) return true;
        return false;
    }
};

// The game may change the picture from line to line: a wave, a round window, a sky.
class FrameSource {
public:
    virtual ~FrameSource() = default;
    // The picture as it is when this line is drawn. Called once for each line, from top to bottom.
    // The list of sprites and the colours are the same for all lines.
    virtual const Frame& line(int y) = 0;
    virtual PictureMemory tile_memory() { return {}; }
};

// The finished picture, line by line
using Pixels = std::array<Colour, screen_width * screen_height>;

// Nobody will see this picture, but what the game changes from line to line has to happen all the same
inline void leave_out(FrameSource& source) {
    for (int y = 0; y < screen_height; ++y) source.line(y);
}

}  // namespace renderers
