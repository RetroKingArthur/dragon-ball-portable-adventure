#include "Game/Enemies/Wilds/Pterosaur.hpp"

#include "Game/Levels/Ground.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {

bool Pterosaur::enter() {
    if (!appear({.name = "pterosaur", .tiles = 42, .box = {-8, -8, 8, 16}, .first_hit_step = 5})) return false;
    begin_to_fly();
    if (it().variant != dives && patrols()) around_.make(std::make_unique<PterosaurBomb>(around_, it(), Body::Pair{8, 23}));
    return true;
}

void Pterosaur::begin_to_fly() {
    start(patrols() ? &Pterosaur::patrol : &Pterosaur::fly, 0);
    float_freely();
    it().speed.y = 0;
    it().timer = static_cast<std::int16_t>(by_level(0x180, 0x200, 0x280, 0x300));
}

void Pterosaur::fly() {
    go_faster(96, it().timer);
    follow(around_.data().path("pterosaur"));
}

void Pterosaur::patrol() {
    constexpr int usual_way = 90;
    const auto& area = place().area;
    const bool has_area = area.width >= 120;
    const int left = has_area ? place().x + area.x : place().x - usual_way;
    const int right = has_area ? place().x + area.x + area.width : place().x + usual_way;
    const int x = it().place.x >> 8;
    if (it().variant <= last_that_turns) {
        const auto look = [&](bool to_the_left) {
            if (it().flags.looks_left != to_the_left) set_attacked(false);
            it().flags.looks_left = to_the_left;
        };
        if (x < left) look(false);
        if (x > right) look(true);
    }
    if (it().variant != dives) {
        if (opponent().shows_in(x - 8, (it().place.y >> 8) - 10, 16, 180)) return begin_to_pass();
    } else if (!has_attacked() && can_dive(left, right)) {
        return begin_to_aim();
    }
    fly();
}

// He is below, not far ahead, and there is room
bool Pterosaur::can_dive(int left, int right) {
    constexpr int near = 90;
    if (opponent().place.y <= it().place.y) return false;
    const bool to_the_left = it().flags.looks_left;
    const int distance = (to_the_left ? it().place.x - opponent().place.x : opponent().place.x - it().place.x) >> 8;
    const int room = to_the_left ? (it().place.x >> 8) - left : right - (it().place.x >> 8);
    return distance > 0 && distance < near && room > near;
}

void Pterosaur::begin_to_aim() {
    start(&Pterosaur::aim, 1);
    float_freely();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(24, 16, 8, 8));
}

void Pterosaur::aim() {
    if (--it().timer != 0) return;
    start(&Pterosaur::dive, 1);
    float_freely();
    it().set_speed(0, 0);
    strike(30);
    const int below = (opponent().place.y - it().place.y) >> 8;
    it().timer = below > 100 ? 3 : below > 64 ? 2 : 1;
}

void Pterosaur::dive() {
    const int before = it().speed.y;
    ends_strike_once_it_hit();
    if (follow(around_.data().path("pterosaur-dive"))) {
        set_attacked(true);
        begin_to_return();
    } else if (it().speed.y != before) {
        it().speed.y = static_cast<std::int16_t>(it().speed.y * it().timer);
    }
}

void Pterosaur::begin_to_pass() {
    start(&Pterosaur::pass, 4);
    float_freely();
    it().speed.y = -128;
    go(by_level(0x180, 0x200, 0x280, 0x300));
    set_attacked(true);
    stop_striking();
}

void Pterosaur::pass() {
    constexpr int comes_back = 2;
    if (it().variant != comes_back || ++it().timer <= 12) return;
    it().variant = dives;
    begin_to_return();
}

void Pterosaur::begin_to_return() {
    start(&Pterosaur::go_back, 1);
    float_freely();
    it().speed.y = 0;
}

void Pterosaur::go_back() {
    constexpr int fastest = 0x140;
    const int height = it().place.y >> 8;
    if (std::abs(place().y - height) <= 3) it().place.y = place().y * parts_of_pixel;
    if (place().y == it().place.y >> 8) return begin_to_fly();
    int speed = it().speed.y;
    speed = place().y > height ? std::min(speed + 96, fastest) : std::max(speed - 96, -fastest);
    it().speed.y = static_cast<std::int16_t>(speed + around_.data().numbers("pterosaur-swing").at(static_cast<std::size_t>(it().timer >> 2 & 7)) * 2);
    ++it().timer;
}

bool PterosaurBomb::enter() {
    begin_as_shot();
    if (!show_bomb(13)) return false;
    me().before = {from_.x * parts_of_pixel, from_.y * parts_of_pixel};
    ThingState::Flags& flags = me().flags;
    flags.repeats = flags.falls = flags.goes_through = flags.no_hits = flags.stays_when_far = flags.is_still = true;
    does_ = Does::hangs;
    return true;
}

void PterosaurBomb::hang() {
    const ThingState* const carrier = owner();
    if (carrier == nullptr) {
        me().flags.gone = true;
        return;
    }
    me().flags.looks_left = carrier->flags.looks_left;
    me().place = {carrier->place.x - me().ahead(me().before.x), carrier->place.y + me().before.y};
    if (static_cast<const PlacedState*>(carrier)->more().own_28 || carrier->flags.guards) drop();
}

void PterosaurBomb::drop() {
    begin_to_fall();
    me().flags.is_still = me().flags.stays_when_far = me().flags.no_hits = false;
    me().sprite.variant = 12;
    me().before = me().place;
}

void PterosaurBomb::fall() {
    if (me().flags.goes_through) {
        me().contact = {};
        if (!around_.ground_around(me()).touches_anything(me().body())) me().flags.goes_through = false;
    }
    if (me().contact.ground) explode();
}

void PterosaurBomb::explode() {
    Bomb::explode();
    me().nothing_from[ThingState::body_box] = 0xffff;
}

}  // namespace game
