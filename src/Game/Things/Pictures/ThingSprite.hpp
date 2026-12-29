#pragma once
// The picture of a thing, and its boxes.
#include "Engine/Renderer/Sprites/Sprite.hpp"

#include <cstdint>

namespace game {

struct ThingSprite {
    struct Flags {
        std::uint8_t matrix : 5;
        bool turned : 1;
        bool double_area : 1;
        bool see_through : 1;
        bool window : 1;
        bool mosaic : 1;
        bool mirrored : 1;
        bool upside_down : 1;
        std::uint8_t priority : 2;
        bool ended : 1;
        bool unused_15 : 1;
        std::uint8_t unused_16 : 2;
        bool keeps_colours : 1;
        bool keeps_tiles : 1;
        std::uint8_t unused_20 : 4;
        std::uint8_t unused_24 : 2;
        bool new_tiles : 1;  // the original notes it for a kind of frame that the game does not have
        std::uint8_t unused_27 : 5;
    };
    static constexpr int order_step = 64;
    static constexpr std::uint32_t nowhere = 0;
    static constexpr std::uint32_t first_tile = 0x06010000;  // of all sprites
    static constexpr std::uint8_t nothing_yet = 0xff;        // the variant that runs, when the animation has to begin

    std::uint32_t tiles;  // where they are, `nowhere` if there are none
    std::uint32_t frame;
    Flags flags;
    std::uint16_t animation;
    std::uint16_t position;
    std::int16_t x;
    std::int16_t y;
    std::int16_t order;  // times `order_step`
    std::int16_t time;
    std::uint16_t running;
    std::uint8_t variant;
    std::uint8_t running_variant;
    std::uint8_t speed;
    std::uint8_t first_piece;
    std::uint8_t pieces;
    std::uint8_t palette;
    engine::SpriteBox boxes[2];  // where it can be hit, and where it hits

    engine::AnimationName name() const { return {animation, variant}; }
    void show(engine::AnimationName what) {
        animation = what.number;
        variant = what.variant;
    }
    void begin_again() { running_variant = nothing_yet; }
    void set_order(int now) { order = static_cast<std::int16_t>(now * order_step); }

    // Everything new, but not the boxes
    void set_up(std::uint32_t place, int in_order, engine::AnimationName what, int colours, Flags how);

    engine::Sprite read() const;
    // What an animation changes
    void take(const engine::Sprite& sprite, bool new_frame);
};
static_assert(sizeof(ThingSprite::Flags) == 4 && sizeof(ThingSprite) == 0x30);

}  // namespace game
