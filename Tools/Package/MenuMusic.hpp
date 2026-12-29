#pragma once
// The beginning of a song as a WAV file, as the game plays it: for the menu of the PSP, which plays it while the game is chosen.
#include "Engine/Assets/Assets.hpp"

#include <cstdint>
#include <vector>

namespace tools {

// Two channels, 44100 samples a second. It fades out at the end
std::vector<std::uint8_t> wav_of_song(const engine::Assets& assets, int song, int seconds);

}  // namespace tools
