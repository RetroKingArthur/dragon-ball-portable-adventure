#pragma once
// The game may change the picture from line to line; most of the time it does not. Neighbouring lines that can be drawn at once are one strip.
#include "Engine/Renderer/Frame/Windows.hpp"

#include <vector>

namespace renderers::chip {

struct Strip {
    struct Scroll {
        int x = 0;
        int y = 0;
        bool operator==(const Scroll&) const = default;
    };

    int from = 0;
    int to = 0;  // not included
    std::array<Scroll, 4> scrolls;
    std::array<Scroll, 2> turned;  // where the third and the fourth background are in the first line, in 1/256
    int above_part = 0;
    int below_part = 0;
    LineParts parts;
    std::size_t part_count = 0;

    std::span<const LinePart> all_parts() const { return std::span(parts).first(part_count); }
};

class Strips {
public:
    // `first` is the first line, `rest` has the others
    std::span<const Strip> read(const Frame& first, FrameSource& rest);
    // How far the turned backgrounds move with each line
    const std::array<Strip::Scroll, 2>& by_line() const { return by_line_; }

private:
    static Strip look(const Frame& picture, int y);
    bool goes_on(const Strip& strip, const Strip& line, const Frame& picture) const;

    std::vector<Strip> strips_;
    std::array<Strip::Scroll, 2> by_line_{};
};

}  // namespace renderers::chip
