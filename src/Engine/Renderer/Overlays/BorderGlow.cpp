#include "Engine/Renderer/Overlays/BorderGlow.hpp"

#include <algorithm>

namespace renderers::border_glow {

Glow glow_of(const Pixels& picture) {
    constexpr int part_width = screen_width / width, part_height = screen_height / height;
    using Sum = std::array<int, 3>;
    std::array<Sum, width * height> sums{};
    for (int y = 0; y < screen_height; ++y)
        for (int x = 0; x < screen_width; ++x) {
            const Colour colour = picture[static_cast<std::size_t>(y * screen_width + x)];
            Sum& sum = sums[static_cast<std::size_t>(y / part_height * width + x / part_width)];
            for (std::size_t i = 0; i < sum.size(); ++i) sum[i] += colour >> (5 * i) & 31;
        }
    // Each together with those around it, otherwise single parts could still be seen
    Glow glow{};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            std::uint32_t& result = glow[static_cast<std::size_t>(y * width + x)];
            result = 0xff000000;
            for (std::size_t i = 0; i < 3; ++i) {
                int sum = 0;
                for (int down = -1; down <= 1; ++down)
                    for (int right = -1; right <= 1; ++right)
                        sum += sums[static_cast<std::size_t>(std::clamp(y + down, 0, height - 1) * width + std::clamp(x + right, 0, width - 1))][i];
                constexpr int most = 9 * part_width * part_height * 31;
                result |= static_cast<std::uint32_t>(sum * brightness / most) << (8 * i);
            }
        }
    return glow;
}

}  // namespace renderers::border_glow
