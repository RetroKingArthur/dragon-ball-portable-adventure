#include "Engine/Renderer/Sprites/TileSpace.hpp"

#include <algorithm>

namespace engine {

namespace {
constexpr std::uint32_t tile_size = 32;
}

void TileSpace::open(Size size) {
    const bool everything = size == Size::everything;
    limit_ = everything ? 1024 : 512;
    first_ = everything ? 0x10000 : 0x14000;
    clear();
}

std::uint32_t TileSpace::take(int tiles) {
    const std::optional<int> first = find(tiles);
    return first ? first_ + static_cast<std::uint32_t>(*first) * tile_size : no_room;
}

void TileSpace::give_back(std::uint32_t place) {
    if (place != no_room && place >= first_) taken_.at((place - first_) / tile_size / block) = 0;
}

std::optional<int> TileSpace::find(int tiles) {
    const auto wanted = static_cast<std::size_t>((tiles + block - 1) / block);
    const auto end = static_cast<std::size_t>(limit_ / block);
    for (std::size_t first = 0; first < end;) {
        if (taken_[first] != 0) {
            first += taken_[first];
            continue;
        }
        if (first + wanted > end) return {};
        const auto next = std::find_if(taken_.begin() + static_cast<std::ptrdiff_t>(first), taken_.begin() + static_cast<std::ptrdiff_t>(first + wanted),
                                       [](std::uint16_t blocks) { return blocks != 0; });
        const auto free = static_cast<std::size_t>(next - taken_.begin()) - first;
        if (free == wanted) {
            taken_[first] = static_cast<std::uint16_t>(wanted);
            return static_cast<int>(first) * block;
        }
        ++first;
    }
    return {};
}

}  // namespace engine
