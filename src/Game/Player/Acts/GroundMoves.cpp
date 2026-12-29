#include "Game/Player/Acts/GroundMoves.hpp"

#include "Game/Player/Helpers/Helpers.hpp"

#include <cstdlib>
#include <utility>

namespace game {
namespace {

enum Look : std::int16_t {
    stands = 0,
    rides = 1,
    walks = 2,
    walks_charging = 3,
    runs = 4,
    skids = 5,
    comes_to_rest = 6,
    lands = 11,
    guards_himself = 28,
    poses = 29,
    begins_charging = 44,
    charges = 45,
    begins_charging_in_air = 49,
    charges_in_air = 50,
    dashes = 57,
    dash_ends = 58,
    hops_back = 59,
    hop_ends = 60,
};

constexpr int starts_to_run = 202;
constexpr int footprints = 79;  // the animation of what is seen below his feet

}  // namespace

void PlayerGroundMoves::begin(Act act) {
    switch (act) {
        case Act::stand: return begin_stand();
        case Act::hover: return begin_hover();
        case Act::ride_cloud: return begin_ride();
        case Act::run: return begin_run();
        case Act::skid: return begin_skid();
        case Act::dash: return begin_dash();
        case Act::hop_back: return begin_hop_back();
        case Act::rush: return begin_rush();
        case Act::guard:
            player_.take_up(act, guards_himself);
            me().speed = {};
            me().flags.dashes = me().flags.falls = me().flags.never_falls = false;
            return;
        case Act::walk:
            player_.take_up(act, walks);
            me().flags.dashes = me().flags.falls = me().flags.never_falls = false;
            me().flags.repeats = true;
            return;
        default: return;
    }
}

void PlayerGroundMoves::step(Act act) {
    switch (act) {
        case Act::stand: return stand();
        case Act::hover: return hover();
        case Act::guard: return guard();
        case Act::ride_cloud: return ride();
        case Act::walk: return walk();
        case Act::run: return run();
        case Act::skid: return skid();
        case Act::dash: return dash();
        case Act::hop_back: return hop_back();
        case Act::rush: return rush();
        default: return;
    }
}

bool PlayerGroundMoves::leaves_ground() {
    if (player_.falls_out()) return true;
    if (!me().contact.ground) {
        player_.start(Act::fall);
        return true;
    }
    return player_.jumps(Player::From::anywhere);
}

bool PlayerGroundMoves::guards() {
    if (!can(PlayerSheet::guards) || !player_.held(key::guard)) return false;
    player_.start(Act::guard);
    return true;
}

// Whatever he did before ends here, and what he does next depends on where he is
void PlayerGroundMoves::begin_stand() {
    constexpr int can_run_for = 4;
    PlayerState& player = me();
    const bool has_walked = player_.does(Act::walk);
    const bool has_fallen = player_.does(Act::fall);
    player.blows_on_ground = player.blows_in_air = 0;
    player.gravity = static_cast<std::int16_t>(speeds().gravity);
    player.fastest_fall = static_cast<std::int16_t>(speeds().fall);
    player.flags.guards = player.flags.hidden = false;
    player_.be_touchable();
    if (player.contact.ground) player.air_time = 0;
    if (can(PlayerSheet::flies)) return player_.start(Act::hover);
    player_.tell(PlayerMoment::stands);
    if (player.more().rides_cloud) {
        if (!player.contact.ground && player.cloud_height != 0) return player_.start(Act::fall);
        player.more().has_jumped_again = false;
        return player_.start(Act::ride_cloud);
    }
    if (!player.contact.ground) return player_.start(Act::fall);
    player.more().has_jumped_again = false;
    if ((can(PlayerSheet::walks) || can(PlayerSheet::runs)) && player.speed.x != 0)
        return player_.start(player.flags.dashes && can(PlayerSheet::runs) ? Act::run : Act::walk);
    player_.take_up(Act::stand, has_fallen ? lands : stands);
    player.flags.dashes = player.flags.falls = player.flags.never_falls = false;
    player.flags.repeats = !has_fallen;
    if (has_walked && speeds().run_step < speeds().brake) player.timer = can_run_for;
}

// True when another act has begun
bool PlayerGroundMoves::sets_off() {
    if (!player_.can_steer()) return false;
    const bool taps = me().timer != 0 && (me().pressed & key::sideways) != 0;
    const bool holds = player_.held(key::sideways);
    const auto begins = [&](Act act) {
        player_.start(act);
        return true;
    };
    if (can(PlayerSheet::walks)) {
        if (taps && can(PlayerSheet::runs)) return begins(Act::run);
        if (taps && can(PlayerSheet::dashes)) return begins(Act::dash);
        return holds && begins(Act::walk);
    }
    if (!holds) return false;
    if (can(PlayerSheet::dashes)) return begins(Act::dash);
    if (can(PlayerSheet::rushes)) return begins(Act::rush);
    return can(PlayerSheet::hops) && begins(Act::jump);
}

void PlayerGroundMoves::look_while_standing() {
    PlayerState& player = me();
    if (player.more().charges && player_.sheet().shows_charging) return player_.show_charging(begins_charging, charges);
    const auto show_pose = [&] {
        player.action = poses;
        player.flags.repeats = player.flags.ended = false;
    };
    const PlayerSheet::Pose pose = player_.sheet().pose;
    const bool holds_pose = player.action == poses && ((pose == PlayerSheet::Pose::up && !player.flags.ended && player_.held(key::up)) ||
                                                       (pose == PlayerSheet::Pose::down && player_.held(key::down)));
    if (player.action == lands) {
        if (!player.flags.ended) return;
        player.action = stands;
        player.flags.repeats = true;
        return;
    }
    if (!holds_pose) {
        player.action = stands;
        player.flags.repeats = true;
    }
    if ((pose == PlayerSheet::Pose::up && (player.pressed & key::up) != 0) || (pose == PlayerSheet::Pose::down && player_.held(key::down))) show_pose();
}

void PlayerGroundMoves::stand() {
    if (leaves_ground() || guards() || player_.strikes()) return;
    PlayerState& player = me();
    player_.open_menu();
    player_.slow_down_fast();
    if (player.timer != 0) --player.timer;
    if (sets_off()) return;
    look_while_standing();
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.more().charges && player.action == stands && player_.sheet().shows_charging) {
        player.action = begins_charging;
        player.flags.repeats = false;
    }
    player_.looks_down();
}

void PlayerGroundMoves::begin_hover() {
    PlayerState& player = me();
    player.gravity = static_cast<std::int16_t>(speeds().gravity);
    player.fastest_fall = static_cast<std::int16_t>(speeds().fall);
    player.more().has_jumped_again = false;
    player_.take_up(Act::hover, stands);
    player.flags.dashes = player.flags.falls = player.flags.never_falls = false;
    player.flags.repeats = true;
}

void PlayerGroundMoves::hover() {
    if (player_.falls_out() || guards() || player_.strikes()) return;
    PlayerState& player = me();
    if (player.timer != 0) player_.open_menu();
    player.timer = 1;
    player_.hover();
    if (player.more().charges) {
        player_.show_charging(begins_charging, charges);
    } else if (player.action != lands || player.flags.ended) {
        player.action = stands;
        player.flags.repeats = true;
    }
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.more().charges && (player.pressed & key::wave) != 0) {
        player.action = begins_charging;
        player.flags.repeats = false;
    }
    player_.looks_down();
}

bool PlayerGroundMoves::can_dash_back() { return can(PlayerSheet::dashes) && (me().pressed & (me().flags.looks_left ? key::right : key::left)) != 0; }

void PlayerGroundMoves::guard() {
    constexpr int stays_ready = 8;  // steps after a hit
    PlayerState& player = me();
    if (can(PlayerSheet::flies) ? player_.falls_out() : leaves_ground()) return;
    if (player_.strikes()) return;
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    player_.open_menu();
    if (can_dash_back() || !player_.held(key::guard)) {
        const Act next = can_dash_back() ? Act::hop_back : Act::stand;
        player.flags.guards = false;
        return player_.start(next);
    }
    ++player.timer;
    if (player.shake_time != 0) player.count = stays_ready;
    if (player.count != 0 && --player.count == 0) player.flags.guards = false;
}

void PlayerGroundMoves::begin_ride() {
    PlayerState& player = me();
    player_.take_up(Act::ride_cloud, rides);
    player.flags.dashes = player.flags.falls = false;
    player.flags.never_falls = player.flags.repeats = true;
    player.speed.y = 0;
    if (!player.more().rides_cloud) player_.make_cloud();
    player.more().rides_cloud = true;
}

void PlayerGroundMoves::ride() {
    PlayerState& player = me();
    if (can(PlayerSheet::jumps) && player_.pressed(key::jump) && !player.contact.ceiling) return player_.start(Act::jump);
    if (guards() || player_.strikes()) return;
    player_.open_menu();
    if (player.more().charges) {
        player_.show_charging(begins_charging_in_air, charges_in_air);
    } else if (player.action != lands) {
        player.action = rides;
        player.flags.repeats = true;
    } else if (player.flags.ended) {
        player.action = rides;
    }
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.more().charges && (player.pressed & key::wave) != 0) {
        player.action = begins_charging_in_air;
        player.flags.repeats = false;
    }
    player_.ride();
    if (!player.more().cloud_is_silent) player_.hear_cloud();
}

void PlayerGroundMoves::walk() {
    PlayerState& player = me();
    if (player_.falls_out()) return;
    player_.tell(PlayerMoment::walks);
    if (player.more().charges) {
        player.action = walks_charging;
        player.sprite.speed = static_cast<std::uint8_t>(player_.sheet().charging_walk_pace);
    } else {
        player.action = walks;
        player.sprite.speed = 16;
    }
    if (!player.contact.ground) return player_.start(Act::fall);
    if (player_.jumps(Player::From::anywhere) || guards() || player_.strikes()) return;
    player_.open_menu();
    if (can(PlayerSheet::runs) || can(PlayerSheet::dashes)) {
        if (player.timer == 0)
            ++player.timer;
        else if (player_.pressed_ahead())
            return player_.start(can(PlayerSheet::runs) ? Act::run : Act::dash);
    }
    player_.run();
    if (player.speed.x == 0) {
        player_.tell(PlayerMoment::stops_walking);
        return player_.start(Act::stand);
    }
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    player_.looks_down();
    if (can(PlayerSheet::raises_dust)) raise_dust();
}

void PlayerGroundMoves::raise_dust() {
    constexpr engine::AnimationName smoke{69, 2};
    constexpr int step = 8;
    PlayerState& player = me();
    ++player.steps_in_act;
    if (player.steps_in_act % step == 0) {
        player_.puff({player.left - 8, player.bottom}, smoke, {0, 0x70}, {0, -0x11});
        player_.tell(PlayerMoment::steps_hard);
    }
    if (player.steps_in_act % (step * 2) == 0) player_.dust(player.left - 8, player.bottom);
}

void PlayerGroundMoves::begin_run() {
    constexpr int until_dust = 28;
    PlayerState& player = me();
    player_.take_up(Act::run, runs);
    player.sprite.speed = static_cast<std::uint8_t>(player_.sheet().run_pace);
    player.flags.dashes = player.flags.repeats = true;
    player.flags.falls = player.flags.never_falls = false;
    player.timer = until_dust;
    player_.play(starts_to_run);
}

void PlayerGroundMoves::run() {
    constexpr int dust_each = 32;
    PlayerState& player = me();
    if (leaves_ground() || guards() || player_.strikes()) return;
    player_.open_menu();
    player_.run();
    if (player.speed.x == 0) return player_.start(Act::stand);
    if (!player_.held(key::sideways)) return player_.start(Act::walk);
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.timer++ % dust_each == 0) player_.dust(0, player.bottom + 6);
    player_.looks_down();
}

void PlayerGroundMoves::begin_skid() {
    PlayerState& player = me();
    player_.take_up(Act::skid, skids);
    player.flags.dashes = player.flags.falls = player.flags.never_falls = false;
    player.flags.repeats = true;
    player_.show_flash({player.place.x, player.place.y + (player.bottom + 6) * 256}, {footprints, 6});
}

void PlayerGroundMoves::skid() {
    constexpr int slow = 64;
    PlayerState& player = me();
    if (leaves_ground() || guards() || player_.strikes()) return;
    player_.open_menu();
    player_.slow_down_fast();
    if (std::abs(player.speed.x) < slow && player.action != comes_to_rest) {
        player.action = comes_to_rest;
        player.flags.repeats = player.flags.ended = false;
    }
    if (player.action == comes_to_rest && player.flags.ended) return player_.start(Act::stand);
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
}

void PlayerGroundMoves::begin_dash() {
    constexpr int slower_by_charging = 128;
    PlayerState& player = me();
    player_.take_up(Act::dash, dashes);
    player_.turn_by_buttons();
    player.flags.dashes = player.flags.repeats = true;
    player.flags.falls = player.flags.never_falls = false;
    int speed = speeds().dash_begins;
    if (player.more().charges && speed > slower_by_charging) speed -= slower_by_charging;
    player.set_speed(player.ahead(speed), 0);
    player_.play(starts_to_run);
    player_.dust(0, player.bottom - 3);
}

void PlayerGroundMoves::dash() {
    constexpr int ends_in = 4;
    PlayerState& player = me();
    if (leaves_ground() || guards() || player_.strikes()) return;
    player_.open_menu();
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.action == dashes) {
        if (++player.timer <= speeds().dash_time) return;
        const bool goes_on = can(PlayerSheet::dashes_long) && ++player.count < speeds().dash_time && player_.held(player.flags.looks_left ? key::left : key::right);
        if (goes_on) return;
        player.action = dash_ends;
        player.timer = 0;
    } else if (player.action == dash_ends) {
        if (player_.pressed_ahead()) return player_.start(Act::dash);
        player_.slow_down_fast();
        if (++player.timer <= ends_in) return;
        player.speed.x = 0;
        player_.start(Act::stand);
    }
}

void PlayerGroundMoves::begin_hop_back() {
    constexpr int rises = -416;
    PlayerState& player = me();
    player_.take_up(Act::hop_back, hops_back);
    player.flags.dashes = player.flags.falls = player.flags.repeats = true;
    player.flags.never_falls = false;
    player.set_speed(player.ahead(-speeds().dash_begins), rises);
    player_.be_safe();
    player_.play(starts_to_run);
    player.contact = {};
    player.flags.looks_left = !player.flags.looks_left;
    player_.dust(0, player.bottom - 3);
    player.flags.looks_left = !player.flags.looks_left;
}

void PlayerGroundMoves::hop_back() {
    constexpr int longest = 20, ends_in = 3;
    PlayerState& player = me();
    if (player_.falls_out()) return;
    player_.charge();
    player_.hum();
    if (player.contact.ground) player.speed.y = 0;
    const auto end = [&] {
        player_.be_touchable();
        player_.start(Act::stand);
    };
    if (player.action == hops_back) {
        ++player.timer;
        if (player.contact.ground) {
            player.action = hop_ends;
            player.speed.x = 0;
            player.timer = 0;
        }
        if (player.timer > longest) end();
    } else if (player.action == hop_ends && ++player.timer > ends_in) {
        player.speed.x = 0;
        end();
    }
}

void PlayerGroundMoves::begin_rush() {
    PlayerState& player = me();
    player_.take_up(Act::rush, dashes);
    player_.turn_by_buttons();
    player.flags.dashes = player.flags.falls = player.flags.never_falls = false;
    player.flags.repeats = true;
    player.speed = {};
    player_.play(starts_to_run);
    player_.dust(0, player.bottom - 3);
}

// He goes into the ground and comes up at another place
void PlayerGroundMoves::rush() {
    constexpr int digs = 405, slow = 96;
    PlayerState& player = me();
    if (leaves_ground() || player_.strikes()) return;
    player_.charge();
    if (player_.lets_wave_go()) return;
    player_.hum();
    if (player.action == dashes) {
        if (!player.flags.ended) return;
        if (player.timer == 0) {
            player_.be_safe();
            player.flags.hidden = true;
            player_.play(digs);
        }
        player_.run();
        if (player.timer <= speeds().dash_time && !player.contact.wall_ahead) {
            ++player.timer;
            return;
        }
        if (std::abs(player.speed.x) >= slow && !player.contact.wall_ahead) return;
        player.action = dash_ends;
        player.timer = 0;
        player.speed.x = 0;
        player.flags.hidden = false;
        player_.be_touchable();
        player_.play(digs);
    } else if (player.action == dash_ends) {
        if (player_.pressed_ahead()) return player_.start(Act::rush);
        player_.slow_down_fast();
        ++player.timer;
        if (!player.flags.ended) return;
        player.speed.x = 0;
        player_.start(Act::stand);
    }
}

}  // namespace game
