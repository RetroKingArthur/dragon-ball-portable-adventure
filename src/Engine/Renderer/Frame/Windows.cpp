#include "Engine/Renderer/Frame/Windows.hpp"

#include <algorithm>
#include <utility>

namespace renderers {
namespace {

bool inside(int place, int from, int to) { return from <= to ? place >= from && place < to : place >= from || place < to; }

}  // namespace

std::span<const LinePart> cut_by_windows(const Frame& picture, int y, LineParts& parts) {
    const auto& windows = picture.windows;
    if (!windows[0].active && !windows[1].active) {
        parts[0] = {};
        return std::span(parts).first(1);
    }
    std::array<int, 6> edges{0, screen_width, 0, 0, 0, 0};
    std::size_t last = 2;
    for (const Window& window : windows)
        if (window.active && inside(y, window.top, window.bottom))
            for (const int edge : {window.left, window.right}) edges[last++] = std::min(edge, screen_width);
    for (std::size_t i = 1; i < last; ++i)
        for (std::size_t k = i; k > 0 && edges[k] < edges[k - 1]; --k) std::swap(edges[k], edges[k - 1]);
    std::size_t count = 0;
    for (std::size_t i = 0; i + 1 < last; ++i) {
        if (edges[i] == edges[i + 1]) continue;
        LinePart::Rules rules{picture.outside_layers, picture.outside_effects};
        for (const Window& window : windows)
            if (window.active && inside(y, window.top, window.bottom) && inside(edges[i], window.left, window.right)) {
                rules = {window.layers, window.effects};
                break;
            }
        parts[count++] = {edges[i], edges[i + 1], rules};
    }
    return std::span(parts).first(count);
}

}  // namespace renderers
