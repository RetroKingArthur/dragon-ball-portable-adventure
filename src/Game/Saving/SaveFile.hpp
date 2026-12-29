#pragma once
// The form in which the saved games are kept, the same on every machine: a mark, the version, the size and a checksum; then the 512 bytes with the three slots,
// and the places in the story.
#include "Game/Saving/SaveSpace.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace game {

std::vector<std::uint8_t> pack_saves(const SavedBytes& slots, const StoryPlaces& places);
bool are_saves(std::span<const std::uint8_t> bytes);
// False when these are not saved games of this version, or damaged: then nothing has changed
bool unpack_saves(std::span<const std::uint8_t> bytes, SavedBytes& slots, StoryPlaces& places);

}  // namespace game
