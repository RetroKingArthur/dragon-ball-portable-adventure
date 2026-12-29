#pragma once
// Lets a graphics chip draw the picture: backgrounds and sprites are textures with palettes. It says what to put where, the canvas of the machine does it.
//
// Where nothing is mixed or turned, every pixel is the one of the exact renderer. A mixed colour can be one step of 31 away, because the chip rounds differently,
// and at the edges of the pixels of something turned another pixel can win.
#include "Engine/Renderer/Chip/SpriteGroups.hpp"
#include "Engine/Renderer/Chip/Strips.hpp"
#include "Engine/Renderer/Chip/TilePage.hpp"

namespace renderers::chip {

class ChipRenderer {
public:
    explicit ChipRenderer(Canvas& canvas) : canvas_(canvas) {}

    // Rare things (large squares, windows in the form of a sprite) are left to the other renderers. The first line decides.
    static bool can_draw(const Frame& first);
    // `first` is the first line, `rest` has the others
    void draw(const Frame& first, FrameSource& rest);

private:
    // One background, or the sprites with one priority
    struct Layer {
        unsigned number;
        int priority;
    };
    // How a layer is drawn in one part of the screen
    struct Look {
        bool faded = false;
        bool mixed = false;
        unsigned behind = 0;  // the layers that were drawn before
        bool marks = false;   // somebody in front looks at the marks
    };
    struct Palettes {
        std::span<Colour> plain;
        std::span<Colour> faded;
    };

    void prepare_palettes(const Frame& picture);
    void prepare_pages(const Frame& picture, std::span<const Strip> strips);
    void list_layers(const Frame& picture);
    void draw_part(const Frame& picture, const Strip& strip, const LinePart& part);
    bool needs_marks(const Frame& picture, const LinePart& part) const;
    // Calls draw_with(paint) once, or once for the pixels that are mixed and once for the others
    template <class Draw>
    void paint(const Frame& picture, const Strip& strip, unsigned layer, const Look& look, const Palettes& palettes, Paint paint, Draw draw_with);
    void draw_background(const Frame& picture, const Strip& strip, const LinePart& part, unsigned number, const Look& look);
    void draw_sprites(const Frame& picture, const Strip& strip, int priority, const Look& look);
    void write_depth(const Strip& strip);
    void draw_group(const SpriteGroup& group);
    void draw_straight(const Background& background, const TilePage& page, const Strip& strip, const LinePart& part, Strip::Scroll place, bool downwards);
    void draw_turned(const Background& background, const TilePage& page, const Strip& strip, const LinePart& part, Strip::Scroll place, Strip::Scroll by_line);
    void draw_rectangle(int u, int v, int step_u, int step_v, const Rect& at, int round);

    Canvas& canvas_;
    Strips strips_;
    std::array<TilePage, 4> pages_;
    SpriteGroups sprites_;
    std::span<const SpriteGroup> groups_;
    Palettes backgrounds_;
    Palettes sprites_colours_;
    std::array<Layer, 8> layers_{};
    std::size_t layer_count_ = 0;
    bool sprites_apart_ = false;  // where sprites lie on each other, only the first one is drawn at all
    std::span<Corner> corners_;
    std::size_t corners_used_ = 0;
};

}  // namespace renderers::chip
