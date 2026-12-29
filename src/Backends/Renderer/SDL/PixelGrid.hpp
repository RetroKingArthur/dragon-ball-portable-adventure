#pragma once
// How dark each point of the screen gets for the fine lines between the pixels of the picture.
#include <cstdint>
#include <vector>

namespace platforms::sdl {

// For a picture of the game that is so large on the screen: grey values, with eight bits for each of the three colours, to be multiplied with it.
// Empty when it is so small that the lines would be all there is.
std::vector<std::uint32_t> pixel_grid(int width, int height);

}  // namespace platforms::sdl
