// What the buttons begin in many acts, always in the same way.
#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int sound_of_cloud = 217;

}  // namespace

bool Player::energy_counts() {
    const LevelState::Mode& mode = around_.level().mode;
    return !mode.catch_korin && !mode.rock_crushing;
}

bool Player::falls_out() {
    PlayerState& player = it();
    if (player.health <= 0 || player.more().may_fall_out) return false;
    if (player.place.y >> 8 < around_.bottom() + (player.bottom - 8) * 2) return false;
    player.health = 0;
    start(Act::thrown);
    return true;
}

bool Player::jumps(From from) {
    if (!pressed(key::jump)) return false;
    PlayerState& player = it();
    if (can(PlayerSheet::jumps) && (from == From::anywhere || player.contact.ground || can(PlayerSheet::flaps))) {
        const bool up = held(key::up);
        if (up && can(PlayerSheet::jumps_high))
            start(Act::high_jump);
        else if (up && !player.more().has_cloud && can(PlayerSheet::has_pole) && energy_counts())
            start(Act::rise_on_pole);
        else
            start(Act::jump);
        return true;
    }
    if (can(PlayerSheet::jumps_once_more) && !player.more().has_jumped_again) {
        start(Act::jump);
        player.more().has_jumped_again = true;
        return true;
    }
    if (can(PlayerSheet::bounces)) {
        player.more().has_jumped_again = true;
        start(Act::jump);
        player.more().has_jumped_again = true;
        return true;
    }
    if (can(PlayerSheet::dashes_in_air)) {
        start(Act::dash_in_air);
        return true;
    }
    return false;
}

bool Player::strikes() {
    if (around_.level().mode.catch_korin) {
        if ((it().pressed & key::strike) == 0) return false;
        start(Act::throw_himself);
        return true;
    }
    if (!parts_->character->strike()) return false;
    around_.tools().sound.stop(sound_of_cloud);
    return true;
}

bool Player::lets_wave_go() {
    PlayerState& player = it();
    const bool sends = can(PlayerSheet::sends_waves);
    if (sends && held(key::wave)) return false;
    if (sends && player.more().charges) {
        player.more().charges = false;
        stop_glowing();
        if (player.charging >= PlayerState::cell) {
            parts_->character->send_wave();
            return true;
        }
    }
    if (sends) player.more().charges = false;
    player.charging = std::max<std::int16_t>(static_cast<std::int16_t>(player.charging >> 1), player.free_charge);
    return false;
}

void Player::charge() {
    PlayerState& player = it();
    if (!energy_counts() || !can(PlayerSheet::sends_waves) || player.energy < PlayerState::cell || !held(key::wave)) return;
    if (!player.more().charges) {
        player.sprite.palette = 0;
        flicker(around_, player, around_.data().flicker("player-2"), ColourFlicker::Kind::until_stopped);
        begin_charge_light(around_, player, sheets_);
    }
    player.more().charges = true;
    const int full_cells = player.energy / PlayerState::cell * PlayerState::cell;
    player.charging = static_cast<std::int16_t>(std::min(player.charging + sheet().charge, full_cells));
}

void Player::pay(int energy) {
    PlayerState& player = it();
    player.energy = static_cast<std::int16_t>(player.energy - energy);
    const int full_cells = (player.energy >> 8) * PlayerState::cell;
    if (player.charging > full_cells) player.charging = static_cast<std::int16_t>(full_cells);
    if (!player.more().charges || player.charging != 0) return;
    player.more().charges = false;
    stop_glowing();
}

int Player::take_charge() {
    const int charge = (it().charging >> 8) - 1;
    it().charging = it().free_charge;
    return charge;
}

bool Player::dashes_again() {
    if (!can(PlayerSheet::dashes) || it().dash_window == 0) return false;
    --it().dash_window;
    if ((it().pressed & key::sideways) == 0) return false;
    start(Act::dash);
    return true;
}

void Player::remember_direction() {
    constexpr int steps = 10;
    if (can(PlayerSheet::dashes) && (it().pressed & key::sideways) != 0) it().dash_window = steps;
}

void Player::hum() {
    constexpr int first = 308, highest = 2;
    if (!can(PlayerSheet::sends_waves) || !it().more().charges || (around_.level().steps & 15) != 0) return;
    play(first + std::min(it().charging / PlayerState::cell, highest));
}

bool Player::jumps_off_wall() {
    constexpr int counts_for = 8;  // steps after he has touched it
    PlayerState& player = it();
    if (!can(PlayerSheet::jumps_off_walls) || player.more().has_cloud) return false;
    if (player.contact.wall_ahead) {
        player.wall_jump_time = counts_for;
        player.wall_jump_button = static_cast<std::uint8_t>(player.flags.looks_left ? key::right : key::left);
    }
    if (player.wall_jump_time == 0 || (player.pressed & key::jump) == 0 || !held(player.wall_jump_button)) return false;
    start(Act::jump_off_wall);
    return true;
}

void Player::touch_down() {
    constexpr int lands = 203;
    it().speed.y = 0;
    play(lands);
    dust_at_feet();
}

void Player::land_heavily() {
    constexpr int thud = 403;
    if (!can(PlayerSheet::is_heavy)) return;
    play(thud);
    shake(6);
}

void Player::land() {
    touch_down();
    land_heavily();
    if (!parts_->character->slides_when_landing()) start(Act::stand);
}

void Player::open_menu() {
    const LevelState::Mode& mode = around_.level().mode;
    const bool can_open = !mode.catch_korin && !mode.rock_crushing && !mode.boss_parade && !mode.small_fry && around_.is_shown();
    if (can_open && (it().pressed & key::menu) != 0 && !it().more().charges) around_.open_menu();
}

bool Player::looks_down() {
    constexpr int waits_for = 8;
    PlayerState& player = it();
    if (!can(PlayerSheet::looks_down)) return false;
    if (!held(key::down)) {
        player.count = 0;
    } else if (player.count >= waits_for) {
        player.flags.only_on_slopes = true;
        return true;
    } else {
        ++player.count;
    }
    return false;
}

void Player::turn_by_buttons() {
    if (held(key::left)) it().flags.looks_left = true;
    if (held(key::right)) it().flags.looks_left = false;
}

bool Player::pressed_ahead() { return (it().pressed & (it().flags.looks_left ? key::left : key::right)) != 0; }

void Player::show_charging(int begins, int goes_on) {
    PlayerState& player = it();
    if (player.action == goes_on || (player.action == begins && !player.flags.ended)) return;
    player.action = static_cast<std::int16_t>(goes_on);
    player.flags.repeats = sheet().repeats_charging;
}

}  // namespace game
