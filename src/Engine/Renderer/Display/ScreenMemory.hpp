#pragma once
// What the backgrounds and sprites on the screen are made of.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Sprites/SpriteList.hpp"

#include <array>
#include <cstdint>

namespace engine {

struct ScreenMemory {
    static constexpr std::uint32_t backgrounds_size = 0x10000;
    static constexpr std::uint32_t sprites_size = 0x8000;  // their tiles lie behind those of the backgrounds
    static constexpr std::uint32_t tiles_size = 0x4000;    // a background's tiles begin at one of four places
    static constexpr std::uint32_t map_size = 0x800;       // its map at one of 32

    std::array<std::uint8_t, backgrounds_size + sprites_size> pictures{};
    std::array<Colour, 512> colours{};  // first those of the backgrounds
    bool has_sprites = false;           // nothing has been shown since the start
    std::array<SpritePiece, SpriteList::room> pieces{};
    std::array<SpriteList::Matrix, SpriteList::orders> matrices{};
};

}  // namespace engine
