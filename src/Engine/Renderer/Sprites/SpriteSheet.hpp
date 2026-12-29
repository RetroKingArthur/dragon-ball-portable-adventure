#pragma once
// A figure: its drawings, the frames that are put together from them, and its animations.
#include <array>
#include <cstdint>
#include <map>
#include <vector>

namespace engine {

// A part of a frame, one rectangle of tiles
struct FramePiece {
    enum class Shape : std::uint8_t { square, wide, high };
    int x = 0;  // from the upper left corner of the frame
    int y = 0;
    Shape shape = Shape::square;
    int size = 0;  // 0 to 3
    int tile = 0;  // the first one, counted from the first tile of the sprite
    int palette = 0;
    bool mirrored = false;
    bool upside_down = false;

    int width() const { return measure()[0]; }
    int height() const { return measure()[1]; }

private:
    std::array<int, 2> measure() const {
        constexpr std::array<std::array<std::array<int, 2>, 4>, 3> all{{
            {{{8, 8}, {16, 16}, {32, 32}, {64, 64}}},
            {{{16, 8}, {32, 8}, {32, 16}, {64, 32}}},
            {{{8, 16}, {8, 32}, {16, 32}, {32, 64}}},
        }};
        return all.at(static_cast<std::size_t>(shape)).at(static_cast<std::size_t>(size));
    }
};

struct Frame {
    int width = 0;
    int height = 0;
    int middle_x = 0;  // the point that is put at the sprite's place
    int middle_y = 0;
    bool mirrored = false;
    bool upside_down = false;
    std::vector<FramePiece> pieces;
};

// The commands between the frames of an animation. A word of 0 or more is a time in steps, the next word is the frame that is shown for so long.
struct SpriteCommand {
    enum : std::int32_t {
        draw = -1,       // drawing, a word without meaning
        colours = -2,    // row of colours, how many palettes behind the sprite's own
        jump_back = -3,  // words
        end = -4,
        box = -6,        // which of the sprite's boxes and what it is, its edges
    };
    static constexpr std::int32_t no_frame = -1;
};

struct SpriteSheet {
    using Drawing = std::vector<std::uint8_t>;  // tiles of 8 x 8 pixels, two pixels in a byte
    // Commands and frames as a row of words, see Engine/Renderer/Sprites/Animator.cpp
    using Script = std::vector<std::int32_t>;

    std::vector<Drawing> drawings;
    std::vector<Frame> frames;
    std::map<int, std::vector<Script>> animations;  // by number, each in several variants
};

}  // namespace engine
