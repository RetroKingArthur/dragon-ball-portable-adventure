#pragma once
// The windows cut a line of the screen into parts, each with its own rules for what is seen there.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <span>

namespace renderers {

struct LinePart {
    struct Rules {
        unsigned layers = Layers::all;
        bool effects = true;
        bool operator==(const Rules&) const = default;
    };

    int from = 0;
    int to = screen_width;  // not included
    Rules rules;
    bool operator==(const LinePart&) const = default;
};

using LineParts = std::array<LinePart, 5>;  // more there cannot be

// Those that are used, from the left to the right. Windows in the form of sprites are not looked at.
std::span<const LinePart> cut_by_windows(const Frame& picture, int y, LineParts& parts);

}  // namespace renderers
