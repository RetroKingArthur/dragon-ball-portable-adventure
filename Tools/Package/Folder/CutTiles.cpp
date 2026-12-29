#include "Tools/Package/Folder/CutTiles.hpp"

#include <stdexcept>

namespace tools {

using namespace engine;

void cut_tile(const IndexedImage& image, int left, int top, std::vector<std::uint8_t>& tiles, int number, bool mirrored, bool upside_down) {
    constexpr std::size_t tile_bytes = 32;
    if (left < 0 || top < 0 || number < 0 || left + tile_side > image.width || top + tile_side > image.height)
        throw std::runtime_error("a tile that is not in its image");
    std::size_t to = static_cast<std::size_t>(number) * tile_bytes;
    if (tiles.size() < to + tile_bytes) tiles.resize(to + tile_bytes);
    for (int y = 0; y < tile_side; ++y) {
        const int line = top + (upside_down ? tile_side - 1 - y : y);
        const auto pixel = [&](int x) {
            const int column = left + (mirrored ? tile_side - 1 - x : x);
            return image.pixels[static_cast<std::size_t>(line * image.width + column)] & 15;
        };
        for (int x = 0; x < tile_side; x += 2) tiles[to++] = static_cast<std::uint8_t>(pixel(x) | pixel(x + 1) << 4);
    }
}

}  // namespace tools
