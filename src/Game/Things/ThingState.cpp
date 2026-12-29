#include "Game/Things/ThingState.hpp"

#include <algorithm>

namespace game {

void ThingState::set_box(const Area& box) {
    left = static_cast<std::int8_t>(box.left);
    top = static_cast<std::int8_t>(box.top);
    right = static_cast<std::int8_t>(box.right);
    bottom = static_cast<std::int8_t>(box.bottom);
}

void ThingState::keep_in(const Area& space) {
    limits[0] = static_cast<std::int16_t>(space.left);
    limits[1] = static_cast<std::int16_t>(space.top);
    limits[2] = static_cast<std::int16_t>(space.right);
    limits[3] = static_cast<std::int16_t>(space.bottom);
}

void ThingState::set_picture_box(Box which, const Area& box) {
    const auto edge = [](int value) { return static_cast<std::int8_t>(value); };
    sprite.boxes[which] = {.kind = 0, .left = edge(box.left), .top = edge(box.top), .right = edge(box.right), .bottom = edge(box.bottom)};
}

Body ThingState::body() const {
    return {.place = place,
            .before = before,
            .speed = {speed.x, speed.y},
            .acceleration = {acceleration.x, acceleration.y},
            .gravity = gravity,
            .fastest_fall = fastest_fall,
            .box = {left, top, right, bottom},
            .limits = {limits[0], limits[1], limits[2], limits[3]},
            .contact = {.ground = contact.ground, .ceiling = contact.ceiling, .wall_ahead = contact.wall_ahead, .wall_behind = contact.wall_behind, .inside = contact.inside == 0xf},
            .looks_left = flags.looks_left,
            .falls = flags.falls,
            .goes_through = flags.goes_through,
            .is_still = flags.is_still,
            .never_falls = flags.never_falls,
            .only_on_slopes = flags.only_on_slopes,
            .is_player = kind == Kind::player};
}

void ThingState::take(const Body& body) {
    place = body.place;
    keep_in(body.limits);
    const auto& touched = body.contact;
    if (touched.inside)
        contact = {true, true, true, true, 0xf};
    else
        contact = {touched.ground, touched.ceiling, touched.wall_ahead, touched.wall_behind, 0};
    flags.falls = body.falls;
    flags.only_on_slopes = body.only_on_slopes;
}

Area ThingState::picture_box(Box which) const {
    const engine::SpriteBox& box = sprite.boxes[which];
    const int x = place.x >> 8;
    const int y = place.y >> 8;
    return {x + box.left, y + box.top, x + box.right, y + box.bottom};
}

bool ThingState::shows_in(int x, int y, int width, int height) const {
    const Area box = picture_box(body_box);
    const auto length = [](int value) { return static_cast<std::uint16_t>(value); };
    return Span{box.left, length(box.right - box.left)}.touches({x, length(width)}) && Span{box.top, length(box.bottom - box.top)}.touches({y, length(height)});
}

int slowed(int value, int step) { return value < 0 ? std::min(value + step, 0) : std::max(value - step, 0); }

}  // namespace game
