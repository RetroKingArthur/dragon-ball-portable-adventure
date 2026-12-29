#pragma once
// What a simple graphics chip can do: it puts rectangles out of textures with palettes onto the picture. Each machine with such a chip has a canvas of its own.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <cstddef>
#include <span>

namespace renderers::chip {

// Its rows lie in blocks of 16 bytes and 8 lines, one block after the other, as the chip reads them best
struct Texture {
    const std::uint8_t* pixels = nullptr;
    int width = 0;  // in pixels, like the others a power of two; behind its edge the texture begins again, or its edge goes on
    int height = 0;
    int row = 0;  // so many pixels lie in a row, of which the texture may use only some
    TileDepth depth = TileDepth::all_colours;
    bool begins_again = true;
    bool operator==(const Texture&) const = default;
};

// Two of them make a rectangle: its upper left corner and the lower right one
struct Corner {
    std::uint16_t u, v;
    std::int16_t x, y;
    std::uint16_t depth;  // more is further in front
};

struct TurnedCorner {
    float u, v, x, y, depth;
};

struct Rect {
    int left = 0;
    int top = 0;
    int right = screen_width;
    int bottom = screen_height;
};

// How the pixels of a texture get onto the picture. Every pixel there can have a mark, which says that others may be mixed with it.
struct Paint {
    enum class Where : std::uint8_t { everywhere, marked, unmarked };
    enum class Mark : std::uint8_t { keep, set, clear };
    enum class Depth : std::uint8_t { ignore, only_write, equal };  // only_write: no pixel changes, equal: only where the depth was written before

    Texture texture;
    const Colour* palette = nullptr;  // 256 colours; those that are seen have bit 15
    int part_of_palette = 0;          // for sixteen colours: which of the sixteen parts
    bool mixed = false;               // with what is there already, in these sixteenths
    int part_in_front = 16;
    int part_behind = 0;
    Where where = Where::everywhere;
    Mark mark = Mark::keep;
    Depth depth = Depth::ignore;
    bool operator==(const Paint&) const = default;
};

class Canvas {
public:
    virtual ~Canvas() = default;
    // For textures, palettes and corners. It is given for good. Reading it is slow, and it may only be changed between begin() and end().
    virtual std::span<std::byte> memory(std::size_t size) = 0;

    // After this the last picture is finished, so that its textures may change
    virtual void begin() = 0;
    virtual void end() = 0;

    virtual void clear_depth() = 0;
    virtual void set_area(const Rect& area) = 0;  // nothing is drawn outside of it
    virtual void fill(Colour colour, bool marked) = 0;
    virtual void use(const Paint& paint) = 0;
    virtual void draw(std::span<const Corner> rectangles) = 0;
    virtual void draw_turned(std::span<const TurnedCorner> fan) = 0;  // triangles that all have the first corner
};

}  // namespace renderers::chip
