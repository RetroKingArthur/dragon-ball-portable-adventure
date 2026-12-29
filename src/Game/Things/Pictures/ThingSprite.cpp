#include "Game/Things/Pictures/ThingSprite.hpp"

namespace game {
namespace {
constexpr std::uint32_t picture_memory = 0x06000000;
}

void ThingSprite::set_up(std::uint32_t place, int in_order, engine::AnimationName what, int colours, Flags how) {
    tiles = place;
    set_order(in_order);
    show(what);
    time = 0;
    begin_again();
    speed = 16;
    palette = static_cast<std::uint8_t>(colours);
    x = y = 0;
    flags = how;
}

engine::Sprite ThingSprite::read() const {
    return {
        .animation = name(),
        .running = {running, running_variant},
        .position = position,
        .time = time,
        .speed = speed,
        .ended = flags.ended,
        .frame = frame,
        .x = x,
        .y = y,
        .order = order >> 6 & 31,
        .priority = flags.priority,
        .kind = static_cast<engine::Sprite::Kind>((flags.see_through ? 1 : 0) | (flags.window ? 2 : 0)),
        .mirrored = flags.mirrored,
        .upside_down = flags.upside_down,
        .mosaic = flags.mosaic,
        .turned = flags.turned,
        .double_area = flags.double_area,
        .matrix = flags.matrix,
        .place = tiles - picture_memory,
        .palette = palette,
        .keeps_tiles = flags.keeps_tiles,
        .keeps_colours = flags.keeps_colours,
    };
}

void ThingSprite::take(const engine::Sprite& sprite, bool new_frame) {
    running = sprite.running.number;
    running_variant = sprite.running.variant;
    position = sprite.position;
    time = sprite.time;
    frame = sprite.frame;
    flags.ended = sprite.ended;
    flags.new_tiles = flags.new_tiles || new_frame;
}

}  // namespace game
