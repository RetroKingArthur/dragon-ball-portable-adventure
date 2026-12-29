#pragma once
// Cuts tiles out of images, for the loaders in this folder.
#include "Tools/Package/Formats/PngReader.hpp"

namespace tools {

using namespace engine;

inline constexpr int tile_side = 8;

// The tile whose upper left corner is at this pixel becomes number `number` of `tiles`: two pixels in a byte
void cut_tile(const IndexedImage& image, int left, int top, std::vector<std::uint8_t>& tiles, int number, bool mirrored = false, bool upside_down = false);

}  // namespace tools
