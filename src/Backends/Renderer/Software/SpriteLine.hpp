#pragma once
// The sprites on one line. They are put together first: which of them is in front does not depend on the backgrounds.
#include "Backends/Renderer/Software/LayerLine.hpp"

#include <vector>

namespace renderers::quick {

class SpriteLine {
public:
    // Once for each picture: the sprites that are on the screen at all
    void begin(const Frame& picture);
    void make(const Frame& picture, int y);

    bool any_see_through() const { return any_see_through_; }
    // Those that stand right in front of the backgrounds with this priority
    template <class Pixel>
    void paint(int priority, Range range, LayerLine<Pixel>& out) const;

private:
    struct Place {
        std::int16_t top;
        std::int16_t bottom;  // not included
        const Sprite* sprite;
    };

    void put(int x, unsigned pixel, unsigned code, int priority);
    void pass_empty(int from, int to, int priority);
    template <TileDepth depth>
    void add(const Frame& picture, const Sprite& sprite, int in_y);
    void add_turned(const Frame& picture, const Sprite& sprite, int in_area);

    std::vector<Place> places_;
    std::array<Code, screen_width> codes_{};  // 0: no sprite
    std::array<std::uint8_t, screen_width> priorities_{};
    Range used_;
    unsigned used_priorities_ = 0;
    bool any_see_through_ = false;
};

}  // namespace renderers::quick
