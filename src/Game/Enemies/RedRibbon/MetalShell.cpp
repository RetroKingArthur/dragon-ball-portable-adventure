#include "Game/Enemies/RedRibbon/MetalShell.hpp"

#include "Game/Things/PlacedState.hpp"
#include "Game/Things/PlayerState.hpp"

namespace game {
namespace {
constexpr int metal_boss = 4;  // a character
}

bool MetalShell::enter() {
    begin_as_look();
    const bool of_player = is_player(*maker());
    const engine::AnimationName look = kind_ == Kind::whole ? engine::AnimationName{125, 1} : engine::AnimationName{0, 0};
    me().sprite.set_up(ThingSprite::first_tile, 0, look, 1, {.priority = 2, .keeps_colours = true, .keeps_tiles = true});
    ThingState::Flags& flags = me().flags;
    flags.hidden = flags.stays_when_far = flags.is_still = flags.never_falls = flags.goes_through = flags.repeats = true;
    flags.no_hits = false;
    if (of_player)
        flags.strikes = true;
    else
        flags.can_be_struck = true;
    me().does[ThingState::body_box] = of_player ? 0x40000021 : 0;
    me().nothing_from[ThingState::body_box] = of_player && kind_ == Kind::front ? 0x23 : 0x402;
    if (kind_ == Kind::front) {
        me().set_picture_box(ThingState::body_box, {-24, 6, 24, 36});
        me().timer = around_.player().character;
    }
    return true;
}

void MetalShell::behave() {
    const ThingState* const who = owner();
    const int character = kind_ == Kind::whole ? metal_boss : me().timer;
    if (who == nullptr || (is_player(*who) && around_.player().character != character)) {
        me().flags.gone = me().flags.no_hits = true;
        return;
    }
    me().place = who->place;
    me().flags.looks_left = who->flags.looks_left;
    me().flags.no_hits = who->flags.no_hits;
    if (kind_ == Kind::front) return;
    if (me().timer != 0)
        --me().timer;
    else
        me().flags.guards = false;
}

void MetalShell::hit_by(ThingState& other) {
    if (kind_ == Kind::front) return;
    constexpr int shakes = 7;
    me().timer = 16;
    me().flags.guards = true;
    ThingState* const who = owner();
    if (who == nullptr) return;
    if (is_player(*who)) {
        std::uint8_t& time = static_cast<PlayerState*>(who)->shake_time_2;
        if (time != 0) return;
        time = shakes;
    } else {
        auto& enemy = static_cast<PlacedState&>(*who);
        if (enemy.shake_time != 0 || enemy.step >= enemy.first_hit_step) return;
        enemy.shake_time = shakes;
    }
    flash_at(around_, &me(), meeting_point(other), {79, 0});
    around_.play(211);
}

}  // namespace game
