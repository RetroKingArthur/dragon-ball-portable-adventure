#pragma once
// The room for sprites' tiles in the picture memory, given out in blocks of four tiles.
#include "Engine/Renderer/Sprites/SpriteRoom.hpp"

#include <array>
#include <optional>

namespace engine {

class TileSpace final : public SpriteRoom {
public:
    static constexpr int block = 4;

    // Everything is free again
    void clear() { taken_.fill(0); }
    void open(Size size) override;
    std::uint32_t take(int tiles) override;
    void give_back(std::uint32_t place) override;

    std::uint32_t first() const { return first_; }  // the place that the first block has
    int limit() const { return limit_; }
    // At the first block of a piece: how many blocks it has, 0 elsewhere
    const std::array<std::uint16_t, 256>& pieces() const { return taken_; }

private:
    // The result is the first tile
    std::optional<int> find(int tiles);

    std::uint32_t first_ = 0;
    int limit_ = 0;  // so many tiles
    std::array<std::uint16_t, 256> taken_{};
};

}  // namespace engine
