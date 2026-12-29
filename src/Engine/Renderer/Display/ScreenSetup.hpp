#pragma once
// How the picture is put together: which layers are on, where they lie, windows and effects. Only numbers; the tiles, maps and colours are elsewhere.
#include "Engine/Renderer/Colours/Palettes.hpp"

#include <array>
#include <cstdint>

namespace engine {

struct ScreenSetup {
    static constexpr std::uint8_t all_backgrounds = 0xf;
    static constexpr std::uint8_t sprites = 0x10;
    static constexpr std::uint8_t backdrop = 0x20;
    // In a window the sixth bit says something else: whether effects work there
    static constexpr std::uint8_t effects = 0x20;

    struct Shown {
        std::uint8_t mode = 0;  // 0: four backgrounds, 1: two and one that can be turned, 2: only two that can be turned
        std::uint8_t layers = 0;
        std::array<bool, 2> windows{};
        bool sprite_window = false;
        bool tiles_in_rows = false;  // of sprites: those of one lie one after the other
        bool blank = false;          // a white screen
    };

    struct Background {
        std::uint8_t priority = 0;  // 0 is in front
        std::uint8_t tiles = 0;     // 0 to 3
        std::uint8_t map = 0;       // 0 to 31
        bool squares = false;
        bool all_colours = false;  // a byte for each pixel
        bool repeats = false;      // only if it is turned: goes on behind its edges
        bool wide = false;
        bool high = false;

        // How many cells one that can be turned has in a row
        int turned_side() const { return 16 << ((wide ? 1 : 0) + (high ? 2 : 0)); }
    };

    struct Scroll {
        std::uint16_t x = 0;
        std::uint16_t y = 0;
    };

    // In 1/256
    struct Turned {
        std::int16_t x_by_pixel = 0;
        std::int16_t x_by_line = 0;
        std::int16_t y_by_pixel = 0;
        std::int16_t y_by_line = 0;
        std::int32_t x = 0;
        std::int32_t y = 0;
    };

    struct Window {
        std::uint8_t left = 0;
        std::uint8_t right = 0;
        std::uint8_t top = 0;
        std::uint8_t bottom = 0;
        std::uint8_t seen = 0;  // layers and `effects`
    };

    // Bits: none, mix, brighter; both together: darker
    struct Effect {
        static constexpr std::uint8_t none = 0;
        static constexpr std::uint8_t mix = 1;
        static constexpr std::uint8_t brighter = 2;
        static constexpr std::uint8_t darker = 3;

        std::uint8_t kind = none;
        std::uint8_t front = 0;   // layers that change
        std::uint8_t behind = 0;  // layers that show through
        // In sixteenths
        std::uint8_t part_in_front = 0;
        std::uint8_t part_behind = 0;
        std::uint16_t strength = 0;
    };

    Shown shown;
    std::array<Background, 4> backgrounds;
    std::array<Scroll, 4> scrolls;
    std::array<Turned, 2> turned;  // the third and the fourth background
    std::array<Window, 2> windows;
    std::uint8_t seen_in_sprites = 0;  // of the kind that is a window
    std::uint8_t seen_outside = 0;
    Effect effect;

    // Whether this background is one that can be turned now
    bool turns(int background) const { return background > 1 && shown.mode != 0; }
};

// A value for each line of the screen. Two tables take turns: one is written while the other is shown.
struct LineValues {
    static constexpr std::size_t room = 320;  // the screen has 160 lines
    enum class Moves : std::uint8_t { nothing, scroll_x, mix, window_edges };

    std::array<std::array<std::uint16_t, room>, 2> tables{};
    std::uint8_t current = 0;  // the one that is written
    std::uint8_t shown = 1;
    Moves moves = Moves::nothing;
    std::uint8_t background = 0;  // for scroll_x
    bool each_line = false;       // was asked for and not ended yet
    bool used = false;            // in the picture of this step

    std::array<std::uint16_t, room>& now() { return tables[current]; }
    void aim(Moves what, int which = 0) {
        moves = what;
        background = static_cast<std::uint8_t>(which);
        each_line = true;
    }
};

// A rectangle of a background's map that is filled at the end of the step
struct AreaToClear {
    static constexpr std::uint8_t to_the_end = 0xff;
    std::uint8_t left = 0;
    std::uint8_t top = 0;
    std::uint8_t right = 0;
    std::uint8_t bottom = 0;
};

// What a step prepares for its picture
struct PreparedPicture {
    ScreenSetup setup{.shown = {.blank = true}};
    LineValues lines;
    std::array<AreaToClear, 4> areas_to_clear{};
    std::array<std::uint8_t, 4> clear_values{};
    std::array<Colour, 256> background_colours{};
    std::array<Colour, 256> sprite_colours{};
    bool new_background_colours = false;
    bool new_sprite_colours = false;

    void colours_have_changed() { new_background_colours = new_sprite_colours = true; }
};

}  // namespace engine
