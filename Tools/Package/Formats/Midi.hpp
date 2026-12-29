#pragma once
// Songs as MIDI files.
#include "Engine/Audio/Music/Song.hpp"

#include <span>

namespace tools {

using namespace engine;

std::vector<sound::SongTrack> read_midi(std::span<const std::uint8_t> file);

}  // namespace tools
