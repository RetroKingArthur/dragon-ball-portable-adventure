#include "Backends/Renderer/SDL/PixelGrid.hpp"

#include "Engine/Renderer/Frame/Frame.hpp"

#include <algorithm>
#include <cmath>

namespace platforms::sdl {
namespace {

// Which part of each point on the screen a line covers; in a pixel of the game it takes the last piece
std::vector<float> covered(int points, int pixels) {
    constexpr float line_width = 0.14F;  // of a pixel
    const float size = static_cast<float>(points) / static_cast<float>(pixels);
    const float line = std::max(size * line_width, 1.0F);
    std::vector<float> parts;
    for (int point = 0; point < points; ++point) {
        const float from = static_cast<float>(point), to = from + 1;
        const float pixel_end = (std::floor(from / size) + 1) * size;
        const auto in_line = [&](float end) { return std::max(std::min(to, end) - std::max(from, end - line), 0.0F); };
        parts.push_back(std::min(in_line(pixel_end) + in_line(pixel_end + size), 1.0F));
    }
    return parts;
}

}  // namespace

std::vector<std::uint32_t> pixel_grid(int width, int height) {
    constexpr int least = 3;  // points for a pixel of the game
    if (width < least * renderers::screen_width || height < least * renderers::screen_height) return {};
    constexpr float strength = 0.22F;
    const std::vector<float> across = covered(width, renderers::screen_width), down = covered(height, renderers::screen_height);
    std::vector<std::uint32_t> grid;
    grid.reserve(across.size() * down.size());
    for (const float y : down)
        for (const float x : across) {
            const auto grey = static_cast<std::uint32_t>(std::lround(255 * (1 - strength * std::max(x, y))));
            grid.push_back(0xff000000 | grey << 16 | grey << 8 | grey);
        }
    return grid;
}

}  // namespace platforms::sdl
