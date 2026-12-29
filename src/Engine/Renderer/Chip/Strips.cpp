#include "Engine/Renderer/Chip/Strips.hpp"

#include <algorithm>

namespace renderers::chip {

Strip Strips::look(const Frame& picture, int y) {
    Strip strip{.from = y, .to = y + 1};
    for (std::size_t i = 0; i < 4; ++i) strip.scrolls[i] = {picture.backgrounds[i].scroll_x, picture.backgrounds[i].scroll_y};
    for (std::size_t i = 0; i < 2; ++i) strip.turned[i] = {picture.backgrounds[i + 2].turn.x, picture.backgrounds[i + 2].turn.y};
    strip.above_part = picture.blending.above_part;
    strip.below_part = picture.blending.below_part;
    strip.part_count = cut_by_windows(picture, y, strip.parts).size();
    return strip;
}

bool Strips::goes_on(const Strip& strip, const Strip& line, const Frame& picture) const {
    for (std::size_t i = 0; i < 4; ++i)
        if (picture.backgrounds[i].visible && picture.backgrounds[i].kind == Background::Kind::tiles && strip.scrolls[i] != line.scrolls[i]) return false;
    const int lines = line.from - strip.from;
    for (std::size_t i = 0; i < 2; ++i) {
        const Background& background = picture.backgrounds[i + 2];
        const Strip::Scroll there{strip.turned[i].x + lines * by_line_[i].x, strip.turned[i].y + lines * by_line_[i].y};
        if (background.visible && background.kind == Background::Kind::turned && line.turned[i] != there) return false;
    }
    return strip.above_part == line.above_part && strip.below_part == line.below_part && std::ranges::equal(strip.all_parts(), line.all_parts());
}

std::span<const Strip> Strips::read(const Frame& first, FrameSource& rest) {
    strips_.clear();
    strips_.push_back(look(first, 0));
    for (int y = 1; y < screen_height; ++y) {
        const Frame& picture = rest.line(y);
        const Strip line = look(picture, y);
        if (y == 1)
            for (std::size_t i = 0; i < 2; ++i) by_line_[i] = {line.turned[i].x - strips_[0].turned[i].x, line.turned[i].y - strips_[0].turned[i].y};
        if (goes_on(strips_.back(), line, picture))
            strips_.back().to = y + 1;
        else
            strips_.push_back(line);
    }
    return strips_;
}

}  // namespace renderers::chip
