// How the player's speed follows the buttons.
#include "Game/Player/Player.hpp"

#include <algorithm>

namespace game {

void Player::slow_down(int by) { it().speed.x = in_16_bits(slowed(it().speed.x, by)); }

void Player::slow_down_flying() {
    slow_down();
    it().speed.y = in_16_bits(slowed(it().speed.y, sheet().speeds.brake));
}

int Player::most(int usual) { return it().more().charges && !sheet().full_speed_charging ? usual >> 1 : usual; }

void Player::speed_up(int by, int most) { it().speed.x = in_16_bits(std::clamp(it().speed.x + by, -most, most)); }

void Player::run() {
    PlayerState& player = it();
    const PlayerSheet::Speeds& speeds = sheet().speeds;
    const int step = player.flags.dashes ? speeds.dash_step : speeds.run_step;
    const int highest = most((player.flags.dashes ? speeds.dash : speeds.run) + (player.flags.falls ? 32 : 0));
    if (!can_steer() || !held(key::sideways)) return slow_down();
    for (const bool left : {false, true}) {
        if (!held(left ? key::left : key::right)) continue;
        stop_at(player.contact.wall_ahead);
        if (left ? player.speed.x <= 0 : player.speed.x >= 0) {
            player.flags.looks_left = left;
            speed_up(left ? -step : step, highest);
        } else if (can(PlayerSheet::skids)) {
            start(Act::skid);
        } else {
            slow_down();
        }
    }
}

void Player::go(int step, int most) {
    const bool left = it().flags.looks_left;
    const bool ahead = held(left ? key::left : key::right);
    stop_at(ahead ? it().contact.wall_ahead : it().contact.wall_behind);
    speed_up(left == ahead ? -step : step, most);
}

void Player::drift() {
    const PlayerSheet::Speeds& speeds = sheet().speeds;
    const ThingState::Flags& flags = it().flags;
    const int step = flags.dashes ? speeds.dash_step : flags.falls ? speeds.air_step : speeds.run_step;
    const int highest = most(flags.dashes ? speeds.dash : flags.falls ? speeds.air : speeds.run);
    if (!can_steer() || !held(key::sideways)) return slow_down();
    go(step, highest);
}

void Player::move_in_air() {
    PlayerState& player = it();
    if (player.more().rides_cloud) return ride();
    const PlayerSheet::Speeds& speeds = sheet().speeds;
    const int highest = most(player.flags.dashes ? speeds.dash : speeds.air);
    if (!can_steer() || !held(key::sideways)) return slow_down(speeds.air_brake);
    for (const bool left : {false, true}) {
        if (!held(left ? key::left : key::right)) continue;
        stop_at(player.contact.wall_ahead);
        player.flags.looks_left = left;
        speed_up(left ? -speeds.air_step : speeds.air_step, highest);
    }
}

// Away from the wall quickly, and back only slowly: whatever is held, he goes on ahead
void Player::leap() {
    constexpr int fast = 48, slow = 4, highest = 0x3a0, highest_back = 0x180;
    PlayerState& player = it();
    const bool looks_left = player.flags.looks_left;
    int limit = 0;
    for (const bool left : {false, true})
        if (held(left ? key::left : key::right)) limit = left == looks_left ? highest : highest_back;
    if (!can_steer() || !held(key::sideways)) return slow_down(sheet().speeds.air_brake);
    for (const bool left : {false, true}) {
        if (!held(left ? key::left : key::right)) continue;
        stop_at(player.contact.wall_ahead);
        speed_up(player.ahead(left == looks_left ? fast : slow), most(limit));
    }
}

void Player::turn_and_go(int step, int most) {
    PlayerState& player = it();
    if (!held(key::sideways)) return slow_down();
    for (const bool left : {false, true}) {
        if (!held(left ? key::left : key::right)) continue;
        player.flags.looks_left = left;
        speed_up(left ? -step : step, most);
        stop_at(player.contact.wall_ahead);
    }
}

void Player::climb(int step, int most) {
    PlayerState& player = it();
    if (!held(key::up | key::down)) {
        player.speed.y = in_16_bits(slowed(player.speed.y, sheet().speeds.brake));
        return;
    }
    if (held(key::up)) {
        player.flags.falls = true;
        player.speed.y = player.contact.ceiling ? in_16_bits(0) : in_16_bits(std::max(player.speed.y - step, -most));
    }
    if (held(key::down)) player.speed.y = player.contact.ground ? in_16_bits(0) : in_16_bits(std::min(player.speed.y + step, most));
}

void Player::hover() {
    const int step = sheet().speeds.run_step;
    const int highest = most(sheet().speeds.run);
    if (!can_steer()) {
        slow_down();
        it().speed.y = in_16_bits(slowed(it().speed.y, sheet().speeds.brake));
        return;
    }
    turn_and_go(step, highest);
    climb(step, highest);
}

void Player::hover_sideways() {
    const int step = sheet().speeds.run_step;
    const int highest = most(sheet().speeds.run);
    if (!can_steer()) return hover();
    if (held(key::sideways))
        go(step, highest);
    else
        slow_down();
    climb(step, highest);
}

void Player::ride() {
    PlayerState& player = it();
    const int step = sheet().speeds.run_step;
    const int highest = most(sheet().speeds.run);
    if (!can_steer()) return slow_down();
    turn_and_go(step, highest);
    if (held(key::up)) player.cloud_speed = player.contact.ceiling ? in_16_bits(0) : in_16_bits(std::max(player.cloud_speed - step * 2, -highest));
    if (held(key::down)) player.cloud_speed = in_16_bits(std::min(player.cloud_speed + step * 2, highest));
}

}  // namespace game
