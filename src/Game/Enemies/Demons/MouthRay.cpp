#include "Game/Enemies/Demons/MouthRay.hpp"

#include "Game/Things/PlacedState.hpp"
#include "Game/Things/PlayerState.hpp"

namespace game {
namespace {

constexpr std::uint8_t weak_ray = 0;  // the pictures: it opens, flies, goes out
constexpr std::uint8_t strong_ray = 9;
constexpr int usual_strike = 119;

}  // namespace

bool MouthRay::enter() {
    constexpr engine::AnimationName colours{146, 0};
    begin_as_shot();
    if (is_from_player())
        me().sprite.set_up(ThingSprite::first_tile + 0x900, 9, colours, 2, {.priority = 2, .keeps_colours = true});
    else if (!give_picture(30, colours))
        return false;
    me().before = {me().ahead(from_.x * parts_of_pixel), from_.y * parts_of_pixel};
    me().more_flags = (strength_ > 0 ? 1u << 28 : 0) | (strength_ > 2 ? 1u << 29 : 0);
    me().flags.goes_through = me().flags.is_still = me().flags.never_falls = me().flags.stays_when_far = true;
    around_.flash();
    around_.play(414);
    const bool is_strong = strength_ > 1;
    me().sprite.show({5, is_strong ? strong_ray : weak_ray});
    me().timer = 24;
    around_.shake(is_strong ? 6 : 5);
    strike_with(usual_strike);
    return true;
}

void MouthRay::strike_with(int number) { strike(number, ThingState::strike_box, me().flags.can_be_struck ? Power::by_setting : Power::own); }

bool MouthRay::goes_on_sending(const ThingState& who) {
    return me().flags.can_be_struck ? static_cast<const PlacedState&>(who).more().stands_firm : reinterpret_cast<const PlayerFlags&>(who.more_flags).sends;
}

void MouthRay::fly_away(const ThingState& who, int speed) {
    ++me().sprite.variant;
    me().flags.repeats = true;
    me().flags.is_still = false;
    me().speed.x = static_cast<std::int16_t>(me().ahead(speed));
    me().place = {who.place.x + me().before.x + me().ahead(0x1c00), who.place.y + me().before.y - 0x500};
}

void MouthRay::behave() {
    const ThingState* const who = owner();
    if (who == nullptr) {
        me().flags.gone = true;
        return;
    }
    if (!goes_on_sending(*who)) return me().vanish();
    const int variant = me().sprite.variant;
    if (variant == weak_ray || variant == strong_ray) me().place = {who->place.x + me().before.x + me().ahead(0x8200), who->place.y + me().before.y};
    ++me().count;
    if (me().flags.has_struck) {
        ++me().charge;
        if (me().charge == 4 && strength_ > 0) me().flags.has_struck = false;
        if (me().charge == 8 && strength_ > 2) strike_with(120);
    }
    switch (variant) {
        case weak_ray:
            if (me().flags.ended) fly_away(*who, 0x480);
            return;
        case strong_ray:
            if (me().flags.ended) fly_away(*who, 0x540);
            return;
        case weak_ray + 1:
        case strong_ray + 1:
            if (--me().timer != 0) return;
            ++me().sprite.variant;
            me().flags.repeats = false;
            me().speed.x >>= 2;
            return;
        case strong_ray + 2:
            if (me().count % 8 == 0) me().flags.has_struck = false;
            [[fallthrough]];
        default:
            if (me().flags.ended) me().flags.gone = true;
    }
}

}  // namespace game
