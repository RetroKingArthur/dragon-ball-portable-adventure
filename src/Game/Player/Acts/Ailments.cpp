// The player burns, freezes, is dizzy or held.
#include "Game/Player/Acts/Pains.hpp"

#include "Game/Things/PlacedState.hpp"
#include "Game/Things/Blow.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

enum Look : std::int16_t {
    is_hurt = 61,
    is_hurt_too = 62,
    is_flung = 63,
    comes_down_again = 64,
    touches = 65,
    lies_there = 66,
    hits_wall = 67,
    stands_up = 68,
    hits_floor = 69,
    is_burnt = 70,
    is_frozen = 71,
    is_dizzy = 72,
    is_stunned = 73,
};
constexpr int gravity_of_flight = 40, fastest_flight = 0x300;
constexpr engine::AnimationName smoke{69, 1}, small_smoke{69, 2};

}  // namespace

// He burns, freezes, or does not know where he is

void PlayerPains::be_well() {
    constexpr int safe = 64;
    PlayerState& it = me();
    it.shake_x = 0;
    it.flags.guards = it.flags.never_falls = it.flags.no_hits = false;
    it.safe_time = safe;
    player_.start(Act::stand);
}

// Buttons help
void PlayerPains::tremble() {
    PlayerState& it = me();
    const bool aside = (it.timer & 2) != 0;
    it.shake_x = aside ? 1 : 0;
    it.shake_y = 0;
    if (it.pressed == 0) return;
    if (aside)
        it.shake_x = 3;
    else
        it.shake_y = 2;
}

void PlayerPains::begin_burning() {
    PlayerState& it = me();
    player_.take_up(Act::burn, is_burnt);
    it.gravity = gravity_of_flight;
    it.fastest_fall = fastest_flight;
    stop_charging();
    it.stun = in_16_bits(it.stun >> 1);
    it.set_speed(0, -0x240);
    it.cloud_speed = 0;
    if (!it.flags.falls && it.more().rides_cloud) it.cloud_height = it.place.y;
    it.contact = {};
    it.flags.never_falls = it.flags.dashes = false;
    it.flags.falls = it.flags.guards = it.flags.no_hits = it.flags.repeats = true;
}

void PlayerPains::burn() {
    constexpr int lasts = 88, hops = -0x240;
    PlayerState& it = me();
    const auto somewhere = [&] {
        const int x = 7 - player_.random(16);
        return Puff::From{x, 7 - player_.random(16)};
    };
    if ((it.timer & 15) == 0) player_.puff(somewhere(), smoke, {0, 0}, {0, -8});
    if ((it.timer & 7) == 0) {
        const Puff::From from = somewhere();
        player_.puff(from, small_smoke, {0, player_.random(16) + 8}, {0, -18});
        shake_machine();
    }
    player_.move_in_air();
    it.cloud_speed = 0;
    if (++it.timer > lasts) {
        if (it.contact.ground) be_well();
        return;
    }
    if (!it.contact.ground || it.cloud_height != 0) return;
    it.flags.falls = true;
    it.flags.never_falls = false;
    it.speed.y = hops;
    if (it.more().rides_cloud) it.cloud_height = it.place.y;
    if (!player_.sheet().is_hero) it.sprite.begin_again();
    if (can(PlayerSheet::is_heavy)) player_.shake(2);
}

void PlayerPains::begin_freezing() {
    PlayerState& it = me();
    player_.take_up(Act::freeze, is_frozen);
    stop_charging();
    it.stun = in_16_bits(static_cast<std::uint16_t>(it.stun) >> 1);
    it.set_speed(0, 0);
    it.flags.never_falls = it.flags.no_hits = true;
    it.flags.falls = it.flags.dashes = false;
    if (player_.sheet().is_hero) it.flags.repeats = true;
}

void PlayerPains::freeze() {
    constexpr int lasts = 56;
    PlayerState& it = me();
    if (it.contact.ground) it.speed.y = 0;
    tremble();
    if (it.pressed != 0) ++it.timer;
    if (++it.timer <= lasts) return;
    for (int i = 0; i < 4; ++i) {
        const int x = 15 - player_.random(32);
        const int y = 15 - player_.random(32);
        player_.puff({x, y}, small_smoke, {0, player_.random(16) + 8}, {0, -18});
    }
    be_well();
}

void PlayerPains::begin_dizziness() {
    PlayerState& it = me();
    stop_charging();
    player_.reset();
    it.stun = 0;
    player_.take_up(Act::dizzy, is_dizzy);
    it.set_speed(0, 0);
    it.flags.never_falls = false;
    it.flags.dashes = it.flags.guards = true;
    shake_machine();
}

void PlayerPains::stagger() {
    constexpr int lasts = 300;
    PlayerState& it = me();
    tremble();
    if (it.pressed != 0) it.timer = in_16_bits(it.timer + 2);
    if (it.contact.ground) it.speed.y = 0;
    if (++it.timer <= lasts) return;
    it.flags.guards = it.flags.dashes = false;
    it.shake_x = 0;
    player_.start(Act::stand);
}

// The devil's ray
void PlayerPains::begin_doom() {
    PlayerState& it = me();
    if (player_.does(Act::stunned)) return;
    stop_charging();
    player_.reset();
    it.stun = 0;
    player_.take_up(Act::stunned, is_stunned);
    it.set_speed(0, 0);
    it.flags.never_falls = it.flags.dashes = false;
    shake_machine();
}

void PlayerPains::wait_for_doom() {
    constexpr int lasts = 80, breaks = 400, lands_heavily = 403;
    PlayerState& it = me();
    tremble();
    if (it.contact.ground) {
        if (it.speed.y != 0 && can(PlayerSheet::is_heavy)) {
            player_.play(lands_heavily);
            player_.shake(6);
        }
        it.speed.y = 0;
    }
    if (++it.timer <= lasts) return;
    player_.play(breaks);
    it.health = 0;
    it.flags.guards = false;
    player_.start(Act::thrown);
}

// Somebody holds him

bool PlayerPains::hold(const ThingState& grip, std::vector<int> times) {
    PlayerState& it = me();
    if (it.flags.belongs_to_scene) return false;
    player_.reset();
    it.held_by = player_.around().name_of(grip);
    player_.take_up(Act::held, is_hurt);
    look_away_from(grip);
    it.does[ThingState::body_box] &= ~std::uint32_t{strikes::can_be_caught};
    it.nothing_from[ThingState::body_box] = 0x1fdff;
    it.does[ThingState::strike_box] = 0;
    it.more().camera_waits = true;
    it.set_speed(0, 0);
    it.flags.is_still = it.flags.goes_through = true;
    times_ = std::move(times);
    it.timer = in_16_bits(times_.front());
    next_time_ = 1;
    return true;
}

void PlayerPains::be_held() {
    PlayerState& it = me();
    ThingState& by = *player_.around().find(it.held_by);
    const ThingState* const holder = player_.around().find(by.owner);
    const auto look_at_him = [&] { it.flags.looks_left = by.place.x <= it.place.x; };
    if (holder == nullptr || !static_cast<const PlacedState*>(holder)->more().catches || static_cast<const PlacedState*>(holder)->health <= 0) {
        look_at_him();
        return let_go({-0x200, -0x200});
    }
    const engine::SpriteBox& hand = by.sprite.boxes[ThingState::body_box];
    it.place = {by.place.x + by.ahead(hand.left * parts_of_pixel), by.place.y + hand.top * parts_of_pixel};
    if (--it.timer > 0) return;
    if (it.timer < 0) look_at_him();
    take_health(by);
    it.timer = in_16_bits(times_.at(next_time_++));
    if (it.timer < 0) return let_go({-holder->push_x[ThingState::strike_box], holder->push_y[ThingState::strike_box]});
    it.sprite.begin_again();
    if (player_.sheet().reels_when_held) it.action = player_.random(2) != 0 ? is_hurt_too : is_hurt;
}

void PlayerPains::let_go(Body::Pair push) {
    PlayerState& it = me();
    it.flags.is_still = it.flags.goes_through = it.flags.hidden = false;
    it.more().camera_waits = false;
    player_.be_touchable();
    it.set_speed(it.ahead(push.x), push.y);
    it.held_by = ThingName::nobody;
    player_.start(Act::thrown);
}

}  // namespace game
