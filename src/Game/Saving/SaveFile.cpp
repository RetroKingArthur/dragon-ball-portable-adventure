#include "Game/Saving/SaveFile.hpp"

#include <algorithm>
#include <array>
#include <cstring>

namespace game {
namespace {

struct SaveFile {
    std::array<char, 4> mark;
    std::uint16_t version;
    std::uint16_t size;      // of everything
    std::uint32_t checksum;  // of what follows
    SavedBytes slots;
    StoryPlaces::Bytes places;
};
constexpr std::array mark{'D', 'B', 'A', 'A'};
constexpr std::uint16_t version = 1;  // another one as soon as anything in it changes, also in StoryPlace. Since 1.0.0 people have files: a new version has to read the older ones
constexpr std::size_t head = offsetof(SaveFile, slots);
static_assert(sizeof(SaveFile) == 12 + 512 + 204);

// FNV-1a
std::uint32_t checksum(std::span<const std::uint8_t> bytes) {
    std::uint32_t sum = 0x811c9dc5;
    for (const std::uint8_t byte : bytes) sum = (sum ^ byte) * 0x01000193;
    return sum;
}

}  // namespace

std::vector<std::uint8_t> pack_saves(const SavedBytes& slots, const StoryPlaces& places) {
    SaveFile file{.mark = mark, .version = version, .size = sizeof(SaveFile), .checksum = 0, .slots = slots, .places = places.bytes()};
    std::vector<std::uint8_t> bytes(sizeof file);
    std::memcpy(bytes.data(), &file, sizeof file);
    file.checksum = checksum(std::span(bytes).subspan(head));
    std::memcpy(bytes.data(), &file, sizeof file);
    return bytes;
}

bool are_saves(std::span<const std::uint8_t> bytes) {
    SaveFile file{};
    if (bytes.size() != sizeof file) return false;
    std::memcpy(&file, bytes.data(), sizeof file);
    return file.mark == mark && file.version == version && file.size == sizeof file && file.checksum == checksum(bytes.subspan(head));
}

bool unpack_saves(std::span<const std::uint8_t> bytes, SavedBytes& slots, StoryPlaces& places) {
    if (!are_saves(bytes)) return false;
    SaveFile file{};
    std::memcpy(&file, bytes.data(), sizeof file);
    slots = file.slots;
    places.take(file.places);
    return true;
}

}  // namespace game
