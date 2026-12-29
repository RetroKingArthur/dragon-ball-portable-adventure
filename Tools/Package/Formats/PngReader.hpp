#pragma once
// PNG files with a palette, read by SDL.
#include "Engine/Assets/Assets.hpp"

#include <filesystem>

namespace tools {

// A picture whose pixels are numbers of colours
struct IndexedImage {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;
    std::vector<engine::Colour> colours;
};

// Throws std::runtime_error
IndexedImage read_png(const std::filesystem::path& file);

}  // namespace tools
