#pragma once
// The colours that backgrounds and sprites are drawn with: 16 palettes of 16 colours for each of the two.
#include <cstdint>
#include <span>

namespace engine {

// Red in the lowest five bits, then green, then blue
using Colour = std::uint16_t;

class Palettes {
public:
    virtual ~Palettes() = default;
    // From when on they are seen: in the picture that is being drawn, in the next one, or only when others change too
    enum class When { now, only_now, next, with_others };
    // `first`: 0 to 255
    void load_background(std::span<const Colour> colours, int first) { load_background(colours, first, When::next); }
    virtual void load_background(std::span<const Colour> colours, int first, When when) = 0;
    // From this one on they are again what the screen shows
    virtual void keep_shown_background(int first) = 0;
    // The colour behind everything, on the screen itself; it stays until the colours are loaded again
    virtual void show_backdrop(Colour colour) = 0;
    void load_sprites(std::span<const Colour> colours, int first) { load_sprites(colours, first, When::next); }
    virtual void load_sprites(std::span<const Colour> colours, int first, When when) = 0;
    virtual Colour sprite_colour(int number) const = 0;
    // Two groups of colours change places
    virtual void swap_sprite_colours(int first, int other, int count) = 0;
};

}  // namespace engine
