#pragma once
// A figure on the screen: which picture of which animation it shows, and how.
#include "Engine/Renderer/Sprites/SpriteData.hpp"

#include <cstdint>

namespace engine {

struct Sprite {
    enum class Kind : std::uint8_t { normal, see_through, window };

    AnimationName animation;
    AnimationName running;  // the one that `position` belongs to; when `animation` is another one, that begins from its start
    std::uint16_t position = 0;  // in the script
    std::int16_t time = 0;       // that the frame still stays, in 1/256 of a step
    std::uint8_t speed = 16;     // sixteenths of a step
    bool ended = false;
    static constexpr std::uint32_t nothing = 0xffffffff;
    std::uint32_t frame = nothing;

    std::int16_t x = 0;
    std::int16_t y = 0;
    int order = 0;     // 0 to 31, a lower one is in front
    int priority = 0;  // 0 to 3, against the backgrounds
    Kind kind = Kind::normal;
    bool mirrored = false;
    bool upside_down = false;
    bool mosaic = false;
    // Turned and scaled by a matrix of the SpriteList, in an area of twice the size if it would be cut off
    bool turned = false;
    bool double_area = false;
    int matrix = 0;

    std::uint32_t place = 0;  // of its tiles in the picture memory, in bytes
    int palette = 0;          // 0 to 15
    bool keeps_tiles = false;    // the animation does not load tiles, somebody else has done it
    bool keeps_colours = false;  // the same for colours
};

// A box that hits or can be hit, relative to the sprite's place
struct SpriteBox {
    static constexpr std::int32_t none = -1;
    std::int32_t kind = none;
    std::int8_t left = 0;
    std::int8_t top = 0;
    std::int8_t right = 0;
    std::int8_t bottom = 0;
};

}  // namespace engine
