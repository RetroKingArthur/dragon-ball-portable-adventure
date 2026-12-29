// The player is flung away: he flies, falls, lies there and gets up, or has lost.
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
constexpr int falls_down = 208;
constexpr int gravity_of_flight = 40, fastest_flight = 0x300;
constexpr int fastest_along = 0x280;

}  // namespace

// He is flung away

bool PlayerPains::is_out_of_sight() {
    // Far above the level counts too
    return static_cast<std::uint32_t>(me().place.y >> 8) >= static_cast<std::uint32_t>(player_.around().bottom()) || me().flags.hidden;
}

void PlayerPains::stop_charging() {
    PlayerState& it = me();
    if (!it.more().charges) return;
    it.more().charges = false;
    player_.stop_glowing();
    it.charging = it.free_charge;
}

void PlayerPains::fall_again() {
    PlayerState& it = me();
    it.flags.falls = true;
    if (it.more().rides_cloud)
        it.cloud_height = it.place.y;
    else
        it.flags.never_falls = false;
}

void PlayerPains::shake_machine() {
    constexpr int shakes = 8;
    if (me().more().is_machine) me().shake_time_2 = shakes;
}

void PlayerPains::begin_flight() {
    PlayerState& it = me();
    it.gravity = gravity_of_flight;
    if (!it.more().falls_faster) it.fastest_fall = fastest_flight;
    it.more().falls_faster = false;
    player_.take_up(Act::thrown, is_flung);
    it.flags.dashes = false;
    it.more().charges = false;
    player_.stop_glowing();
    it.charging = it.free_charge;
    it.hit_height = it.place.y;
    const std::uint32_t nothing_from = it.nothing_from[ThingState::body_box];
    player_.be_safe();
    if (it.more().is_hit_again) it.nothing_from[ThingState::body_box] = nothing_from;
    it.more().is_hit_again = false;
    if (it.health <= 0) {
        begin_defeat();
    } else {
        it.count = rises;
        fall_again();
    }
    if (it.speed.y != 0) it.flags.falls = true;
    it.contact = {};
    it.charged_cells = 0;
}

void PlayerPains::begin_defeat() {
    PlayerState& it = me();
    Surroundings& around = player_.around();
    if (around.level().flags.has_clock) it.set_speed(0, 0);
    around.tools().sound.stop_player(0);
    player_.shake(0);
    player_.shake(7);
    it.flags.falls = false;
    it.flags.never_falls = it.flags.is_still = true;
    if (is_out_of_sight()) {
        it.set_speed(0, 0);
        player_.play(player_.sheet().voices.falls);
    }
    it.flags.hidden ? around.flash("hit-hard") : around.flash();
}

void PlayerPains::recover() {
    constexpr int safe = 64, jumps_up = -0x200;
    PlayerState& it = me();
    it.stun = 0;
    player_.be_safe();
    it.safe_time = safe;
    it.flags.guards = it.flags.is_still = false;
    if (!it.more().rides_cloud) it.flags.never_falls = false;
    player_.start(Act::jump);
    it.flags.guards = false;
    it.speed.y = jumps_up;
}

bool PlayerPains::finds_his_feet_in_time() {
    constexpr int too_early = 32;
    PlayerState& it = me();
    if (it.health <= 0) return false;
    if (player_.falls_out()) return true;
    if (it.hit_height >= it.place.y || it.contact.ground) return false;
    if (it.charged_cells <= too_early) {
        ++it.charged_cells;
        return false;
    }
    if (!presses_something()) return false;
    recover();
    return true;
}

void PlayerPains::fly() {
    constexpr int brake = 10, turns_down = -0x120;
    PlayerState& it = me();
    if (it.count != lost) player_.slow_down(brake);
    if (finds_his_feet_in_time()) return;
    switch (it.count) {
        case lost: return wait_for_slow_fall();
        case rises:
            if (presses_something()) ++it.timer;
            if (it.speed.y > turns_down) {
                it.count = comes_down;
                it.action = comes_down_again;
            }
            return fall();
        case comes_down: return fall();
        case bumps: return it.timer <= 3 ? leave_bump() : bounce();
        case bounces: return bounce();
        case lies:
            player_.slow_down(brake);
            return lie();
        case gets_up: return get_up();
        default: return;
    }
}

// Everybody stands still for a while when he is beaten, and is slow then
void PlayerPains::wait_for_slow_fall() {
    constexpr int lasts = 96, slow = 60;
    PlayerState& it = me();
    LevelState::Flags& level = player_.around().level().flags;
    if (++it.timer > lasts) {
        it.timer = 0;
        it.count = rises;
        fall_again();
        it.flags.no_hits = true;
        it.flags.is_still = it.flags.belongs_to_scene = false;
        level.stop_most = false;
        player_.around().slow(slow);
        if (is_out_of_sight())
            it.count = lies;
        else
            player_.play(player_.sheet().voices.falls);
    }
    if (it.timer == 2) it.flags.belongs_to_scene = level.stop_most = true;
}

void PlayerPains::fall() {
    constexpr int early = 4, highest = -0x240;
    PlayerState& it = me();
    if (it.health > 0 && it.timer <= early) {
        ++it.timer;
        if (presses_something()) return recover();
    }
    if (it.contact.wall_behind) {
        it.speed.x = in_16_bits(-it.speed.x);
        return bump(hits_wall);
    }
    if (!it.contact.ground) return;
    it.stun = 0;
    player_.dust_at_feet();
    it.speed.y = in_16_bits(std::max(-it.speed.y, highest));
    bump(hits_floor);
}

void PlayerPains::bump(int look) {
    PlayerState& it = me();
    it.fastest_fall = in_16_bits(speeds().fall);
    shake_machine();
    player_.play(falls_down);
    player_.shake(2);
    it.speed.x = in_16_bits(std::clamp<int>(it.speed.x, -fastest_along, fastest_along));
    it.action = in_16_bits(look);
    it.count = bumps;
    it.timer = 0;
    it.flags.never_falls = it.flags.is_still = true;
    it.flags.falls = false;
}

void PlayerPains::leave_bump() {
    constexpr int lasts = 3;
    PlayerState& it = me();
    ++it.timer;
    const auto move_again = [&] {
        if (!it.more().rides_cloud) it.flags.never_falls = false;
        it.flags.is_still = false;
        it.flags.falls = true;
    };
    if (presses_something()) {
        if (!it.contact.ground) {
            recover();
            it.flags.is_still = false;
            it.flags.falls = true;
            if (!it.more().rides_cloud) it.flags.never_falls = false;
            return;
        }
        player_.dust_at_feet();
        player_.play(falls_down);
        move_again();
        it.flags.guards = false;
        it.count = gets_up;
        it.speed.y = 0;
        return;
    }
    if (it.timer <= lasts) return;
    move_again();
    if (it.more().rides_cloud) it.cloud_height = it.place.y;
}

void PlayerPains::bounce() {
    PlayerState& it = me();
    if (!it.contact.ground && !it.contact.wall_behind) return;
    if (it.count == bumps) {
        player_.shake(3);
        it.action = touches;
        shake_machine();
        it.count = bounces;
        if (it.contact.wall_behind) {
            it.action = hits_wall;
            it.speed.x = in_16_bits(-it.speed.x);
            return;
        }
        it.sprite.begin_again();
        it.action = hits_floor;
        it.speed.y = in_16_bits(-(it.speed.y >> 1));
        it.flags.falls = true;
        if (it.more().rides_cloud) it.cloud_height = it.place.y;
        return;
    }
    if (!it.contact.ground) return;
    player_.dust_at_feet();
    player_.play(falls_down);
    it.action = lies_there;
    it.count = lies;
    it.timer = 0;
    it.speed.y = 0;
    it.flags.falls = false;
}

void PlayerPains::lie() {
    constexpr int shortest = 8, longest = 30;
    PlayerState& it = me();
    ++it.timer;
    if (it.health <= 0) return lose();
    it.fastest_fall = in_16_bits(speeds().fall);
    if (it.timer <= shortest || (it.timer <= longest && it.held == 0)) return;
    it.action = stands_up;
    it.count = gets_up;
    it.speed.x = 0;
}

void PlayerPains::lose() {
    constexpr int fades = 96, lasts = 128, explodes = 504;
    constexpr engine::AnimationName explosion{72, 1};
    PlayerState& it = me();
    Surroundings& around = player_.around();
    it.nothing_from[ThingState::body_box] = 0x402;
    if (it.more().is_machine && (it.timer & 7) == 0) {
        const int x = it.place.x + 0x1000 - player_.random(0x2000);
        const int y = it.place.y + 0x1000 - player_.random(0x2000);
        player_.show_flash({x, y}, explosion);
        player_.play(explodes);
        shake_machine();
    }
    if (it.timer == fades) around.fade_to_black();
    if (it.timer <= lasts) return;

    for (const int effects : {1, 2, 3}) around.tools().sound.stop_player(effects);
    LevelState& level = around.level();
    if (level.flags.loser_goes_back) {
        level.begin_again();
        it.entrance = 0;
        it.level = it.level_before;
    }
    it.flags.guards = false;
    level.flags.is_over = true;
    if (around.save().lives == 0 || level.mode.boss_parade || level.mode.small_fry) {
        it.next_scene = 0;
        level.begin_again();
    }
    it.more().has_left = true;
    around.show_game_over();
}

void PlayerPains::get_up() {
    constexpr int safe = 128;
    PlayerState& it = me();
    if (it.sprite.variant == 0) it.sprite.speed = 32;
    if (!it.flags.ended) return;
    it.sprite.speed = 16;
    it.stun = 0;
    it.flags.guards = false;
    player_.be_safe();
    it.safe_time = safe;
    player_.start(Act::stand);
}

}  // namespace game
