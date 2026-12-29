#include "Game/Player/Acts/AirMoves.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

enum Look : std::int16_t {
    leans_on_wall = 5,
    bends_down = 7,
    rises = 8,
    turns = 9,
    falls = 10,
    jumps_again = 12,  // for those who can
    pole_grows = 12,
    stands_on_pole = 13,
    pole_shrinks = 14,
    dashes_ahead = 39,
    dashes_back = 40,
    dashes_up = 41,
    dashes_down = 42,
};

constexpr int leaves_ground = 200;
constexpr int jumps_high = 201;
constexpr int footprints = 79;
constexpr int slowest_rise = -0x120;

}  // namespace

void PlayerAirMoves::begin(Act act) {
    PlayerState& player = me();
    switch (act) {
        case Act::jump: return begin_jump();
        case Act::high_jump: return begin_high_jump();
        case Act::fall: return begin_fall();
        case Act::jump_off_wall: return begin_jump_off_wall();
        case Act::dash_in_air: return begin_dash();
        case Act::rise_on_pole:
            player_.take_up(act, bends_down);
            player.speed.x = 0;
            player.flags.falls = false;
            player.flags.never_falls = true;
            player.more().sends = false;
            return;
        default: return;
    }
}

void PlayerAirMoves::step(Act act) {
    switch (act) {
        case Act::jump: return jump();
        case Act::high_jump: return high_jump();
        case Act::fall: return fall();
        case Act::jump_off_wall: return jump_off_wall();
        case Act::rise_on_pole: return rise_on_pole();
        case Act::dash_in_air: return dash();
        default: return;
    }
}

void PlayerAirMoves::count_air_time() {
    constexpr int longest = 30000;
    if (can(PlayerSheet::flaps)) me().air_time = in_16_bits(std::min(me().air_time + 1, longest));
}

int PlayerAirMoves::push_off(int speed) { return can(PlayerSheet::flaps) ? speed + me().air_time * speeds().gravity : speed; }

void PlayerAirMoves::turn_down(int speed) {
    PlayerState& player = me();
    player.speed.y = in_16_bits(speed);
    player.timer = 0;
    player.action = turns;
    player.flags.repeats = player.flags.never_falls = false;
}

void PlayerAirMoves::charge_and_hum() {
    player_.charge();
    if (!player_.lets_wave_go()) player_.hum();
}

void PlayerAirMoves::begin_jump() {
    constexpr int sound_of_cloud = 217, weaker_again = 0x180;
    PlayerState& player = me();
    player_.around().tools().sound.stop(sound_of_cloud);
    if (!player_.sheet().counts_jumps) player.blows_in_air = 0;
    if (can(PlayerSheet::flies)) return player_.start(Act::stand);
    player.gravity = in_16_bits(speeds().gravity);
    player.fastest_fall = in_16_bits(speeds().fall);
    player.flags.guards = false;
    player_.take_up(Act::jump, rises);
    if (speeds().jump + player.air_time * speeds().gravity < 0) player.speed.y = in_16_bits(push_off(speeds().jump));
    player.flags.falls = true;
    player.flags.never_falls = false;
    player.flags.repeats = true;
    player.more().sends = false;
    if (!can(PlayerSheet::runs) && !can(PlayerSheet::dashes)) player.flags.dashes = false;
    if (player.contact.ground) player_.show_flash({player.place.x, player.place.y + (player.bottom + 5) * 256}, {footprints, 2});
    player_.play(leaves_ground);
    if (player.more().rides_cloud) player.cloud_height = player.place.y;
    if (can(PlayerSheet::bounces) && player.more().has_jumped_again) {
        player.action = jumps_again;
        player.speed.y = in_16_bits(player.speed.y + weaker_again);
    }
    player.more().has_jumped_again = false;
    player.does[ThingState::strike_box] = 0;
    player_.tell(PlayerMoment::jumps);
}

void PlayerAirMoves::jump() {
    constexpr int bound_for = 4;  // steps at the beginning
    count_air_time();
    if (player_.strikes()) return;
    player_.open_menu();
    PlayerState& player = me();
    if (player.timer > bound_for) {
        if (player_.jumps()) return;
        if (player.contact.ground) return player_.land();
        if (player_.jumps_off_wall()) return;
    } else {
        ++player.timer;
    }
    player_.move_in_air();
    if (player.action == turns) {
        if (player.flags.ended) return player_.start(Act::fall);
    } else {
        if ((!player_.held(key::jump) && player.timer > bound_for) || player.contact.ceiling) player.speed.y = slowest_rise;
        if (player.speed.y >= slowest_rise) {
            player.action = turns;
            player.flags.repeats = player.flags.ended = false;
        }
        player_.tell(PlayerMoment::rises);
    }
    charge_and_hum();
}

void PlayerAirMoves::begin_high_jump() {
    constexpr int already_there = 5;
    PlayerState& player = me();
    player_.take_up(Act::high_jump, bends_down);
    player.speed.x = 0;
    player.more().sends = false;
    player.flags.falls = false;
    player.flags.never_falls = true;
    player_.tell(PlayerMoment::jumps_high);
    if (player.air_time != 0) player.timer = already_there;
}

bool PlayerAirMoves::hits_ceiling() {
    PlayerState& player = me();
    if (!player.contact.ceiling || player.count != 0) return false;
    player_.hit_ceiling();
    player.speed.y = 0;
    player.timer = 0;
    player_.start(Act::fall);
    return true;
}

void PlayerAirMoves::high_jump() {
    constexpr int bends_for = 4, floats_for = 6, slow = -0x60;
    count_air_time();
    if (player_.strikes()) return;
    PlayerState& player = me();
    if (player.action == bends_down) {
        if (++player.timer > bends_for) {
            player.timer = 0;
            player.action = rises;
            if (speeds().high_jump + player.air_time * speeds().gravity < 0) player.speed.y = in_16_bits(push_off(speeds().high_jump));
            if (player.contact.ground) {
                player_.show_flash({player.place.x, player.place.y + (player.bottom + 6) * 256}, {footprints, 3});
                player_.play(jumps_high);
            }
            player.flags.repeats = true;
        }
    } else if (player.action == rises) {
        player_.move_in_air();
        if (++player.timer > floats_for) player.flags.never_falls = false;
        if (player.speed.y > slow) turn_down(player.speed.y);
        if (!player_.held(key::jump) && player.timer > bends_for) turn_down(slow);
        player_.tell(PlayerMoment::rises);
    } else if (player.action == turns) {
        player_.move_in_air();
        if (player.flags.ended) return player_.start(Act::fall);
    }
    if (!hits_ceiling()) charge_and_hum();
}

void PlayerAirMoves::begin_fall() {
    PlayerState& player = me();
    player.flags.guards = false;
    if (can(PlayerSheet::flies)) return player_.start(Act::stand);
    player.gravity = in_16_bits(speeds().fall_gravity);
    player.fastest_fall = in_16_bits(speeds().fall);
    player_.take_up(Act::fall, falls);
    player.flags.falls = player.flags.repeats = true;
    player.flags.never_falls = player.flags.hidden = false;
    if (!can(PlayerSheet::runs)) player.flags.dashes = false;
    player.does[ThingState::strike_box] = 0;
    player_.tell(PlayerMoment::falls);
}

void PlayerAirMoves::fall() {
    if (player_.falls_out()) return;
    player_.open_menu();
    if (player_.jumps()) return;
    const PlayerState& player = me();
    if (player.speed.y >= 0 && player.contact.ground && !player.flags.goes_through) return player_.land();
    if (player_.strikes() || player_.jumps_off_wall()) return;
    player_.move_in_air();
    charge_and_hum();
}

void PlayerAirMoves::begin_jump_off_wall() {
    constexpr int leans_for = 6;
    PlayerState& player = me();
    player_.take_up(Act::jump_off_wall, leans_on_wall);
    player.count = leans_for;
    player.wall_jump_time = 0;
    player.flags.looks_left = (player.wall_jump_button & key::left) == 0;
    player.wall_jump_button = 0;
    player.flags.never_falls = player.flags.falls = player.flags.dashes = false;
    player.flags.is_still = true;
    player_.show_flash({player.place.x, player.place.y + 0xd00}, {footprints, 4});
    player_.play(leaves_ground);
}

void PlayerAirMoves::jump_off_wall() {
    constexpr int leans_for = 6, bound_for = 4;
    constexpr int away = -0x3a0, up = -0x380, begins_to_turn = -0x180;
    PlayerState& player = me();
    if (player_.falls_out()) return;
    if (player.count != 0) {
        --player.count;
        player.shake_y = static_cast<std::int8_t>(player_.around().data().shaking(leans_for - player.count));
        if (player.count != 0) return;
        player.set_speed(player.ahead(away), up);
        player.flags.looks_left = !player.flags.looks_left;
        player.flags.falls = true;
        player.flags.is_still = false;
        player.action = rises;
        player.shake_y = 0;
        return;
    }
    if (player_.strikes()) return;
    player_.open_menu();
    player_.leap();
    if (player.action == turns) {
        if (player.flags.ended) return player_.start(Act::fall);
    } else {
        if (player.contact.ceiling) player.speed.y = slowest_rise;
        if (player.speed.y >= begins_to_turn) {
            player.action = turns;
            player.flags.repeats = player.flags.ended = false;
        }
    }
    if (player.speed.y >= 0 && player.contact.ground) {
        player_.touch_down();
        player_.land_heavily();
        return player_.start(Act::stand);
    }
    if (player.timer <= bound_for)
        ++player.timer;
    else if (player_.jumps_off_wall())
        return;
    charge_and_hum();
}

void PlayerAirMoves::rise_on_pole() {
    constexpr int bends_for = 4, cries_after = 5, grows_for = 10, stands_for = 24, shrinks_for = 4, shrinks_slowly = 12;
    PlayerState& player = me();
    if (player.action != pole_shrinks && player_.strikes()) return;
    if (player.action == bends_down) {
        if (++player.timer > bends_for) {
            player.timer = 0;
            player.action = pole_grows;
            player.speed.y = in_16_bits(speeds().high_jump);
            player_.show_flash({player.place.x, player.place.y + (player.bottom + 6) * 256}, {footprints, 3});
            player_.play(jumps_high);
            player.flags.repeats = true;
        }
    } else if (player.action == pole_grows) {
        constexpr int cry = 903;
        if (player.character == 0 && player.timer == cries_after && player_.random(4) != 0) player_.play(cry);
        if (++player.timer > grows_for) {
            player.timer = 0;
            player.action = stands_on_pole;
        }
    } else if (player.action == stands_on_pole) {
        ++player.timer;
        if ((player.timer > stands_for && !player_.around().shows_nothing()) || !player_.held(key::jump)) {
            player.timer = 0;
            player.action = pole_shrinks;
        }
    } else if (player.action == pole_shrinks) {
        ++player.timer;
        if (player.count != 0 ? player.timer > shrinks_slowly : player.timer > shrinks_for) return player_.start(player.count != 0 ? Act::fall : Act::jump);
    }
    player_.charge();
    player_.hum();
    if (!player_.around().shows_nothing()) hits_ceiling();
}

void PlayerAirMoves::begin_dash() {
    constexpr int fast = 0x480, fast_down = 0x700, diagonal = 181;  // of 256
    PlayerState& player = me();
    if (can(PlayerSheet::flies)) return player_.start(Act::hover);
    player.gravity = 0;
    player.fastest_fall = fast_down;
    player_.take_up(Act::dash_in_air, dashes_ahead);
    player.sprite.begin_again();
    player.flags.falls = player.flags.repeats = player.flags.dashes = true;
    player.flags.never_falls = false;
    player.more().sends = false;
    if (player.speed.x != 0) player.flags.looks_left = player.speed.x < 0;
    player.blows_in_air = 0;
    const bool sideways = player_.held(key::sideways);
    int x = player_.held(key::right) ? fast : player_.held(key::left) ? -fast : 0;
    int y = 0;
    for (const auto& [button, speed] : {std::pair{key::up, -fast}, std::pair{key::down, fast_down}}) {
        if (!player_.held(button)) continue;
        y = sideways ? speed * diagonal >> 8 : speed;
        if (sideways) x = x * diagonal >> 8;
    }
    if (x == 0 && y == 0) y = -fast;
    player.set_speed(x, y);
    if (x != 0)
        player.action = (x < 0) == player.flags.looks_left ? dashes_ahead : dashes_back;
    else
        player.action = y > 0 ? dashes_down : dashes_up;
    if (player.more().rides_cloud) player.cloud_height = player.place.y;
    player.more().has_jumped_again = false;
    player_.play(leaves_ground);
}

void PlayerAirMoves::slow_dash() {
    constexpr int by = 40;
    PlayerState& player = me();
    player_.slow_down(by);
    if (player.speed.y < 0 || player.speed.x != 0) player.speed.y = in_16_bits(slowed(player.speed.y, by));
}

void PlayerAirMoves::dash() {
    constexpr int bound_for = 1, full_for = 3, longest = 40, shortest = 8, ends_after = 5;
    PlayerState& player = me();
    if (player_.falls_out() || player_.strikes()) return;
    if (player.timer++ > bound_for) {
        if (player.timer > full_for) slow_dash();
        if (player_.jumps()) return;
        if (player.contact.ground) return player_.land();
        if (player_.jumps_off_wall()) return;
    }
    if (player.contact.ceiling && player.speed.y < 0) player.speed.y = 0;
    const int ahead = player.speed.x * player.side();
    if ((player.contact.wall_ahead && ahead > 0) || (player.contact.wall_behind && ahead < 0)) player.speed.x = 0;
    ++player.count;
    if (player.count > longest || player.steps_in_act > ends_after || (player.speed.x == 0 && player.speed.y == 0)) {
        player.speed.y = std::max<std::int16_t>(player.speed.y, slowest_rise);
        return player_.start(Act::fall);
    }
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.count > shortest && !player_.held(key::jump)) ++player.steps_in_act;
}

}  // namespace game
