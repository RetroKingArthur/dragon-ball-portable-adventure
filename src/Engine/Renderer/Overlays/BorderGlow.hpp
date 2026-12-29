#pragma once
// What fills the borders beside the picture instead of black: the picture itself, very small and made as large as the whole screen again, so that only its colours are left, and dark.
#include "Engine/Renderer/Frame/Frame.hpp"

namespace renderers::border_glow {

// So many pixels are left of the picture. A graphics chip can make them itself, with these numbers
inline constexpr int width = 16;
inline constexpr int height = 10;
inline constexpr int brightness = 110;  // of 255

// Eight bits for each of red, green and blue, red in the lowest
using Glow = std::array<std::uint32_t, width * height>;
Glow glow_of(const Pixels& picture);

}  // namespace renderers::border_glow
