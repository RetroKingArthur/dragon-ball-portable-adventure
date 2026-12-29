#pragma once
// Recordings as WAV files: one channel, eight bits. Where they repeat stands in the `smpl` part.
#include "Engine/Audio/Music/Song.hpp"

#include <span>

namespace tools {

using namespace engine;

sound::Recording read_wav(std::span<const std::uint8_t> file);

}  // namespace tools
