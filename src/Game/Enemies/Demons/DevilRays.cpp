#include "Game/Enemies/Demons/DevilRays.hpp"

#include "Game/Things/PlacedState.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

constexpr int pictures = 141;  // animations
constexpr int hits_sound = 404;

}  // namespace

bool SmallRay::enter() {
    constexpr engine::AnimationName picture{pictures, 9};
    begin_as_shot();
    if (is_from_player()) {
        me().sprite.set_up(ThingSprite::first_tile + 0xf20, 9, picture, 2, {.priority = 2});
        give_strength();
    } else {
        me().flags.shares_tiles = true;
        if (!give_picture(49, picture)) return false;
        strike(83);
        std::int16_t& power = me().extra_power[ThingState::strike_box];
        power = in_16_bits(power + 44);
        me().set_speed(0x580, 0x580);
    }
    me().flags.goes_through = me().flags.never_falls = true;
    put_before({36, 16});
    me().speed.x = in_16_bits(me().ahead(me().speed.x));
    return true;
}

void SmallRay::give_strength() {
    struct Strength {
        int power;
        Kind kind;
    };
    constexpr std::array<Strength, 4> strengths{{{0, ends_with_hit}, {10, ends_with_hit}, {20, goes_on}, {-8, strikes_often}}};
    strike(83, ThingState::strike_box, Power::own);
    me().set_speed(0x600, 0x600);
    if (charge_ >= static_cast<int>(strengths.size())) return;
    const Strength& mine = strengths[static_cast<std::size_t>(charge_)];
    std::int16_t& power = me().extra_power[ThingState::strike_box];
    power = in_16_bits(power + mine.power);
    me().count = mine.kind;
}

void SmallRay::behave() {
    ThingState::Flags& flags = me().flags;
    if (owner() == nullptr) {
        flags.gone = true;
        return;
    }
    if (me().contact.ground || (me().count == ends_with_hit && flags.has_struck)) {
        me().set_speed(0, 0);
        me().place.y -= parts_of_pixel;
        flags.no_hits = true;
        if (flags.strikes) {
            flags.gone = true;
            return;
        }
    }
    if (me().count == strikes_often && flags.has_struck) {
        if (me().charge == 0) me().set_speed(me().ahead(0x100), 0x100);
        if (++me().charge % 8 == 0) flags.has_struck = false;
        if (me().charge > 30) {
            flags.no_hits = flags.gone = true;
            return;
        }
    }
    if (!flags.no_hits) return;
    ++me().timer;
    flags.hidden = (me().timer & 2) == 0;
    if (me().timer > 24) flags.gone = true;
}

bool DevilsRay::enter() {
    constexpr engine::AnimationName picture{pictures, 0};
    begin_as_shot();
    if (is_from_player())
        me().sprite.set_up(ThingSprite::first_tile + 0xa20, 9, picture, 0, {.priority = 2});
    else if (!give_picture(64, picture))
        return false;
    const auto set_up = [this](ThingSprite& sprite, std::uint32_t tiles, std::uint8_t variant) {
        sprite.set_up(me().sprite.tiles + tiles, 15, {pictures, variant}, me().sprite.palette, {.priority = 2, .keeps_colours = true});
    };
    set_up(start_, 0, 0);
    set_up(middle_, 0x80, 2);
    set_up(end_, 0x300, 3);
    me().flags.goes_through = me().flags.never_falls = true;
    start_x_ = me().place.x >> 8;
    strike(85);
    around_.shake(6);
    return true;
}

void DevilsRay::behave() { does_ == Does::grows ? grow() : close(); }

void DevilsRay::grow() {
    constexpr int piece = 32;
    constexpr int longest = 6;
    const auto reach = [this] { me().set_picture_box(ThingState::strike_box, {-16 - length_ * 16, -16, 16 + length_ * 16, 0}); };
    if (owner() == nullptr) {
        me().flags.gone = true;
        return;
    }
    if (me().timer == 3) reach();
    if (me().timer == 6) {
        me().flags.repeats = true;
        start_.variant = 1;
    }
    const bool is_time = me().timer % 2 != 0;
    if (start_.variant == 1 && is_time) {
        if (me().timer > 19) {
            start_x_ += me().ahead(piece);
        } else if (length_ < longest) {
            ++length_;
            reach();
        }
    }
    me().place.x = (start_x_ + me().ahead(length_ * 16 + 48)) * parts_of_pixel;
    ++me().timer;
}

void DevilsRay::has_hit(ThingState& who) {
    around_.play(hits_sound);
    if (does_ != Does::grows) return;
    const bool is_player = who.kind == ThingState::Kind::player;
    const bool is_safe = is_player ? static_cast<PlayerState&>(who).character == 0 : static_cast<PlacedState&>(who).more().safe_from_ray;
    does_ = is_safe ? Does::closes_and_opens : Does::closes;
    me().count = 0;
    me().owner = around_.name_of(who);
    around_.flash();
    me().flags.no_hits = me().flags.is_still = me().flags.repeats = true;
    me().place = who.place;
    me().sprite.variant = 4;
    me().timer = 0;
}

void DevilsRay::close() {
    constexpr std::uint8_t last = 8;
    if (const ThingState* const who = owner(); who != nullptr) me().place = who->place;
    if (me().sprite.variant == last && me().flags.ended) {
        me().flags.hidden = me().flags.gone = true;
        return;
    }
    const bool opens = does_ == Does::closes_and_opens;
    switch (me().timer) {
        case 4: me().sprite.variant = 5; break;
        case 8: me().sprite.variant = 6; break;
        case 12: me().sprite.variant = 7; break;
        case 80: me().sprite.variant = opens ? 6 : last; break;
        case 84:
            if (opens) me().sprite.variant = 5;
            break;
        case 88:
            if (opens) me().sprite.variant = 4;
            break;
        case 92:
            if (!opens) break;
            me().flags.repeats = false;
            me().sprite.variant = last;
            break;
        default: break;
    }
    ++me().timer;
}

void DevilsRay::draw() {
    constexpr int piece = 32;
    if (does_ != Does::grows) return Shot::draw();
    const auto show_part = [this](int from_start, ThingSprite& sprite) { show_at({(start_x_ + me().ahead(from_start)) * parts_of_pixel, me().place.y}, sprite); };
    const bool is_whole = start_.variant != 0;
    animate(start_);
    if (is_whole) {
        animate(middle_);
        animate(end_);
    }
    show_part(0, start_);
    if (!is_whole) return;
    for (int i = 1; i < length_; ++i) show_part(i * piece + 8, middle_);
    show_part(std::max(length_, 1) * piece + 8, end_);
}

}  // namespace game
