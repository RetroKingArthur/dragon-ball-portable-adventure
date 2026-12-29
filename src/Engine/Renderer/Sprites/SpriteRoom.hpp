#pragma once
// Room for the tiles of sprites that come and go while others stay.
#include <cstdint>

namespace engine {

class SpriteRoom {
public:
    virtual ~SpriteRoom() = default;
    // Empties it, and how much of the picture memory for sprites it may give out. The usual size leaves the first half to those who know their places.
    enum class Size : std::uint8_t { usual, everything };
    virtual void open(Size size) = 0;
    // For so many tiles. The answer is their place in the picture memory, in bytes, as a Sprite wants it.
    // Without enough room it is `no_room`: outside of the memory, what is loaded there gets lost.
    static constexpr std::uint32_t no_room = 0xfa000000;
    virtual std::uint32_t take(int tiles) = 0;
    virtual void give_back(std::uint32_t place) = 0;
};

}  // namespace engine
