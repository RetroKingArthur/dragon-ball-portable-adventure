#include "Game/Player/Acts/Attacks.hpp"

#include "Game/Player/Helpers/Helpers.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {

enum Look : std::int16_t {
    grabs = 39,
    swings = 40,
    raises_pole = 41,
    whirls_pole = 42,
    lowers_pole = 43,
    sends_riding = 46,  // and the next two: holds it, lowers his hands
    sends_standing = 51,
    flies_ahead = 54,
    flies_on = 55,
    gets_up = 56,
};

constexpr int sound_of_pole = 307;

}  // namespace

void PlayerAttacks::begin(Act act) {
    switch (act) {
        case Act::grab: return begin_grab();
        case Act::swing_round: return begin_swing();
        case Act::special: return begin_whirl();
        case Act::throw_himself: return begin_throw();
        case Act::send_wave: return begin_wave();
        default: return;
    }
}

void PlayerAttacks::step(Act act) {
    switch (act) {
        case Act::grab: return grab();
        case Act::swing_round: return swing();
        case Act::special: return whirl();
        case Act::throw_himself: return throw_himself();
        case Act::send_wave: return send();
        default: return;
    }
}

void PlayerAttacks::stop_charging() {
    me().more().charges = false;
    player_.stop_glowing();
}

// He runs into somebody

void PlayerAttacks::begin_grab() {
    PlayerState& it = me();
    player_.take_up(Act::grab, grabs);
    player_.turn_by_buttons();
    it.flags.dashes = false;
    if (!it.more().rides_cloud) it.flags.never_falls = false;
    it.speed.x = in_16_bits(it.ahead(0x280));
    player_.dust(0, it.bottom - 3);
    if (it.character == 0) player_.maybe_cry(1, PlayerSheet::Cries::always);
    begin_grip(player_.around(), it, player_.sheets(), GripKind::grab);
}

void PlayerAttacks::grab() {
    constexpr int longest = 24;
    PlayerState& it = me();
    if (it.contact.ground) it.speed.y = 0;
    if (++it.timer > longest) return player_.start(Act::stand);
    if (it.more().has_grabbed) return player_.start(Act::swing_round);
    player_.charge();
}

// Everybody else stands still while he whirls round him
void PlayerAttacks::begin_swing() {
    PlayerState& it = me();
    player_.take_up(Act::swing_round, swings);
    it.flags.never_falls = it.flags.is_still = it.flags.no_hits = it.flags.belongs_to_scene = true;
    it.more().camera_waits = it.more().is_busy = true;
    it.set_speed(0, 0);
    it.before = it.place;
    Surroundings& around = player_.around();
    around.level().flags.stop_most = true;
    around.flash();
    around.stop(4);
    player_.shake(5);
    if (it.more().charges && it.charging >= PlayerState::cell) it.timer = 1;
}

void PlayerAttacks::swing() {
    constexpr int last_blow = 0x2c0, stops = 24;
    PlayerState& it = me();
    Surroundings& around = player_.around();
    it.place.x += it.ahead(it.speed.x);
    it.place.y += it.speed.y;
    if (it.timer == 0 && it.age == last_blow) {
        around.stop(stops);
        around.flash();
        player_.shake(7);
    }
    if (!it.flags.ended) return;
    around.level().flags.stop_most = false;
    it.flags.belongs_to_scene = it.flags.is_still = it.flags.no_hits = false;
    if (!it.more().rides_cloud) it.flags.never_falls = false;
    it.more().camera_waits = it.more().is_busy = false;
    it.place = it.before;
    it.energy = in_16_bits(it.energy - PlayerState::cell);
    if (!it.more().charges || it.charging < PlayerState::cell) return player_.start(Act::stand);
    stop_charging();
    player_.start(Act::send_wave);
    around.stop(stops);
    around.flash();
}

// With his pole

void PlayerAttacks::begin_whirl() {
    constexpr int strike = 21;
    PlayerState& it = me();
    player_.take_up(Act::special, raises_pole);
    player_.turn_by_buttons();
    it.flags.dashes = false;
    player_.hit_with(strike);
    it.set_speed(0, 0);
    player_.play(player_.sheet().voices.special);
    player_.around().flash();
    player_.shake(4);
    player_.be_safe();
    stop_charging();
    it.charging = it.free_charge;
    it.energy = in_16_bits(it.energy - PlayerState::cell);
    player_.play(sound_of_pole);
}

void PlayerAttacks::whirl() {
    constexpr int whirls_for = 32, last_strike = 22, last_sound = 128;
    PlayerState& it = me();
    // Here it does no harm to be far above the level
    if (it.place.y >= 0 && player_.falls_out()) return;
    if (it.contact.ground) it.speed.y = 0;
    switch (it.action) {
        case raises_pole:
            if (!it.flags.ended) return;
            it.action = whirls_pole;
            it.flags.repeats = true;
            return;
        case whirls_pole:
            if ((it.timer & 63) == 0) {
                for (int side = 0; side < 2; ++side) {
                    player_.short_dust(-8);
                    it.flags.looks_left = !it.flags.looks_left;
                }
            }
            if ((it.timer & 15) == 0) player_.shake(2);
            if ((it.timer & 7) == 0) {
                player_.play(sound_of_pole);
                it.flags.has_struck = false;
            }
            if (++it.timer <= whirls_for) return;
            it.flags.repeats = false;
            it.action = lowers_pole;
            player_.around().flash();
            player_.shake(4);
            player_.hit_with(last_strike);
            player_.play(sound_of_pole);
            return;
        case lowers_pole:
            if (it.age == last_sound) player_.play(sound_of_pole);
            if (!it.flags.ended) return;
            player_.be_touchable();
            return player_.start(Act::stand);
        default: return;
    }
}

// Himself

void PlayerAttacks::begin_throw() {
    constexpr int slowest = 0x2a0, strike = 19, longest = 20;
    PlayerState& it = me();
    player_.take_up(Act::throw_himself, flies_ahead);
    player_.turn_by_buttons();
    it.flags.dashes = it.flags.never_falls = false;
    if (std::abs(it.speed.x) < slowest) it.speed.x = in_16_bits(it.ahead(slowest));
    it.speed.y = std::max(it.speed.y, in_16_bits(0));
    player_.hit_with(strike);
    if (it.character == 0) player_.maybe_cry(1, PlayerSheet::Cries::always);
    if (it.contact.ground) player_.dust(0, it.bottom - 3);
    it.timer = longest;
}

void PlayerAttacks::hit_the_mark() {
    PlayerState& it = me();
    it.set_speed(it.ahead(128), 0);
    it.flags.never_falls = true;
    if (--it.timer == 0) player_.start(Act::stand);
}

void PlayerAttacks::throw_himself() {
    PlayerState& it = me();
    switch (it.action) {
        case flies_ahead:
            if (it.flags.has_struck) {
                it.action = flies_on;
                hit_the_mark();
                if (!player_.does(Act::throw_himself)) return;
            }
            if (it.flags.ended) it.action = flies_on;
            return;
        case flies_on:
            if (it.flags.has_struck) return hit_the_mark();
            if (it.flags.ended) it.action = gets_up;
            return;
        case gets_up:
            player_.slow_down();
            if (it.flags.ended) player_.start(Act::stand);
            return;
        default: return;
    }
}

// A wave

void PlayerAttacks::begin_wave() {
    constexpr std::array<int, 4> steps{4, 4, 42, 58};
    PlayerState& it = me();
    player_.take_up(Act::send_wave, sends_riding);
    player_.turn_by_buttons();
    it.flags.dashes = it.flags.falls = false;
    it.more().sends = true;
    it.flags.never_falls = true;
    it.speed.y = std::max(it.speed.y, in_16_bits(0));
    it.count = in_16_bits((it.charging >> 8) - 1);
    it.timer = in_16_bits(steps[it.count >= 0 && it.count < 3 ? static_cast<std::size_t>(it.count) : 3] + player_.sheet().sends_longer);
    it.charging = it.free_charge;
    if (it.contact.ground && !it.more().has_cloud) player_.dust(0, it.bottom - 3);
    if (!it.more().rides_cloud) it.action = sends_standing;
    const PlayerSheet::Voices& voices = player_.sheet().voices;
    if (const int cry = it.count <= 2 ? voices.small_wave : voices.large_wave; cry != 0) player_.play(cry);
}

void PlayerAttacks::send() {
    constexpr int sinks = 2, fastest = 64;
    PlayerState& it = me();
    const bool rides = it.more().rides_cloud;
    if (!rides) it.speed.y = in_16_bits(std::min(it.speed.y + sinks, fastest));
    if (it.contact.ground) it.speed.y = 0;
    const int first = rides ? sends_riding : sends_standing;
    switch (it.action) {
        case sends_riding:
        case sends_standing:
            player_.slow_down_fast();
            if (!it.flags.ended) return;
            it.action = in_16_bits(first + 1);
            it.flags.repeats = true;
            send_wave(player_.around(), it, player_.sheets(), it.count & 0xff);
            // It pushes him back
            if (it.count > 1) it.speed.x = in_16_bits(it.ahead(it.count > 2 ? -64 : -32));
            return;
        case sends_riding + 1:
        case sends_standing + 1:
            if (--it.timer == 0) {
                it.speed.x = 0;
                it.action = in_16_bits(first + 2);
                it.flags.repeats = false;
            }
            if (it.count > 1 && it.contact.ground && !it.more().has_cloud && (it.timer & 15) == 0) player_.short_dust(0);
            return;
        case sends_riding + 2:
        case sends_standing + 2:
            if (!it.flags.ended) return;
            it.more().sends = false;
            it.flags.guards = false;
            return player_.start(Act::stand);
        default: return;
    }
}

}  // namespace game
