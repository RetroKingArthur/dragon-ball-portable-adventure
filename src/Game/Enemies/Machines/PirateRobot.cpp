#include "Game/Enemies/Machines/PirateRobot.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"
#include "Game/Things/StrikeBits.hpp"

#include <cstdlib>

namespace game {
namespace {
constexpr int takes_off = 402;  // sounds
constexpr int comes_down = 403;
constexpr int lifts_off = 408;
constexpr int swings = 306;
}  // namespace

bool PirateRobot::enter() {
    if (!come({.looks = "pirate-robot", .box = {-12, -10, 12, 14}, .first_hit_step = first_hit, .tiles = 162, .picture = {142, 0}})) return false;
    PlacedFlags& more = it().more();
    more.keeps_being_hit = more.is_machine = more.ends_in_own_way = true;
    begin_to_wait();
    return true;
}

void PirateRobot::guard() {
    it().more().stands_firm = it().more().own_28 = true;
    if (forgets_hits()) forget_hits();
    choose_attack();
}

int PirateRobot::way_to_opponent() { return it().ahead(opponent().place.x - it().place.x); }

void PirateRobot::begin_hovering(void (PirateRobot::*begin)()) {
    it().more().own_30 = true;
    (this->*begin)();
}

void PirateRobot::choose() {
    struct Shares {
        int hop, long_hop, hop_back, jump, attack;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const Shares shares = distance < 0x2000   ? (it().contact.wall_behind ? Shares{1, 6, 0, 1, 8} : Shares{1, 1, 5, 1, 8})
                          : distance < 0x5000 ? Shares{1, 0, 1, 2, 9}
                          : distance < 0x7800 ? Shares{4, 0, 1, 2, 9}
                                              : Shares{4, 3, 0, 3, 6};
    switch (pick(number, {shares.hop, shares.long_hop, shares.hop_back, shares.jump, shares.attack})) {
        case 0: return begin_to_hop(1);
        case 1: return begin_to_hop(3);
        case 2: return begin_to_hop(-1);
        case 3: return begin_to_jump();
        case 4: return choose_attack();
        default: return;
    }
}

void PirateRobot::choose_attack() {
    struct Shares {
        int run, run_in_air, swing, shoot, shoot_in_air, flames;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const bool weak = is_weakened();
    Shares shares = distance < 0x3000   ? (weak ? Shares{4, 8, 0, 0, 4, 0} : Shares{8, 5, 0, 0, 3, 0})
                    : distance < 0x6000 ? (weak ? Shares{0, 5, 0, 2, 5, 4} : Shares{1, 4, 0, 2, 3, 6})
                                        : Shares{0, 1, 0, 8, 2, 5};
    if (distance < 0x3000 && way_to_opponent() < 0) {  // he is behind it
        shares.run = shares.run_in_air = 0;
        shares.swing = 14;
    }
    switch (pick(number, {shares.run, shares.run_in_air, shares.swing, shares.shoot, shares.shoot_in_air, shares.flames})) {
        case 0: return begin_to_run();
        case 1: return begin_hovering(&PirateRobot::begin_to_run);
        case 2: return begin_to_swing();
        case 3: return begin_to_shoot();
        case 4: return begin_hovering(&PirateRobot::begin_to_shoot);
        case 5: return begin_flames();
        default: return;
    }
}

void PirateRobot::begin_attack(void (PirateRobot::*what)(), Step step) {
    start(what, step);
    it().set_speed(0, 0);
    it().more().stands_firm = true;
}

void PirateRobot::end_attack() {
    it().more().stands_firm = false;
    begin_to_wait();
}

void PirateRobot::rise_if_it_hovers() {
    if (!hovers()) return;
    it().timer = in_16_bits(by_level(40, 40, 20, 20));
    it().path_step = 24;
    it().speed.y = -0x100;
    it().flags.falls = true;
    around_.play(lifts_off);
}

void PirateRobot::keep_away(int distance) { way_to_opponent() < distance ? go_faster(-72, 0x200) : slow_down(64); }

void PirateRobot::begin_to_wait() {
    if (it().health <= 0) {
        begin_to_break(breaks);
        return;
    }
    stand_ready();
    start(&PirateRobot::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    const bool goes_on_at_once = [this] {
        switch (it().level) {
            case 0: return is_weakened() && chance(4) == 0;
            case 1: return is_weakened() ? chance(2) == 0 : chance(4) == 0;
            default: return chance(2) != 0;
        }
    }();
    if (goes_on_at_once) choose();
}

void PirateRobot::wait() {
    if (!stands()) return begin_to_fall();
    constexpr int soon = 9;
    it().speed.y = 0;
    if (it().timer % 8 == 0 && (chance(2) != 0 || it().level != 0) && sees_opponent(-28, -40, 64, 88) && it().timer > soon) it().timer = soon;
    if (--it().timer <= 0) {
        it().timer = in_16_bits(by_level(56, 28, 28, 28));
        return choose();
    }
    if (it().timer % 4 != 0 || (it().level == 0 && chance(2) == 0) || !reaches_opponent()) return;
    stand_ready();
    begin_to_swing();
}

void PirateRobot::begin_to_hop(int times) {
    start(&PirateRobot::hop, hops);
    look_at_player();
    it().set_speed(0, -0x100);
    it().count = in_16_bits(times);
    it().timer = in_16_bits(std::abs(times) * 32);
    around_.play(lifts_off);
}

void PirateRobot::hop() {
    go_faster(it().count >= 0 ? 32 : -32, 0x220);
    do_not_sink();
    if (--it().timer < 0) {
        it().speed.y = 0;
        return choose();
    }
    if (it().timer % 2 == 0 && (it().level != 0 || chance(2) != 0) && reaches_opponent()) {
        stand_ready();
        return begin_to_swing();
    }
    stir_ground(it().timer);
}

void PirateRobot::begin_to_jump() {
    start(&PirateRobot::jump, crouches);
    look_at_player();
    it().set_speed(0, -0x200);
    it().flags.falls = true;
    set_weight(8, 0x300);
    it().timer = 1;  // only then it steers
    around_.play(takes_off);
}

void PirateRobot::begin_to_fall() {
    start(&PirateRobot::jump, falls);
    it().set_speed(0, 0);
    it().flags.falls = it().flags.repeats = true;
    stand_ready();
}

void PirateRobot::steer_in_air() {
    look_at_player();
    const int distance = distance_x();
    if (distance < 0x1800)
        go_faster(-12, 0x220);
    else if (distance < 0x3000)
        slow_down(16);
    else
        go_faster(12, 0x220);
}

void PirateRobot::land() {
    it().set_speed(0, 0);
    it().step = has_landed;
    it().flags.repeats = false;
    around_.play(comes_down);
    around_.shake(6);
    dust_on_both_sides({-24, 14});
}

void PirateRobot::jump() {
    switch (it().step) {
        case crouches:
            if (!ended()) return;
            it().step = rises;
            it().flags.repeats = true;
            return;
        case has_landed:
            if (!ended()) return;
            return it().timer != 0 && (chance(2) != 0 || it().level != 0) ? choose_attack() : begin_to_wait();
        case rises:
            if (it().speed.y > -64) {
                it().step = falls;
                it().gravity = 50;
            }
            break;
        default: break;
    }
    if (it().timer != 0) steer_in_air();
    if (stands()) land();
}

void PirateRobot::begin_to_run() {
    begin_attack(&PirateRobot::run, gets_ready_to_run);
    look_at_player();
    it().timer = in_16_bits(by_level(24, 18, 8, 6));
    it().path_step = static_cast<std::uint8_t>(by_level(24, 10, 6, 2));
    strike(89);
    constexpr ThingState::Box blades = ThingState::strike_box;
    it().does[blades] |= strikes::hard;
    it().extra_power[blades] = in_16_bits(it().extra_power[blades] + 10);
    it().push_x[blades] = 0x200;
    it().push_y[blades] = -0x200;
    rise_if_it_hovers();
    show_anger();
}

void PirateRobot::run() {
    do_not_sink();
    if (it().step == gets_ready_to_run && is_strong() && reaches_opponent()) {
        calm_down_again();
        stand_ready();
        return begin_to_swing();
    }
    switch (it().step) {
        case gets_ready_to_run:
            if (!ended() || --it().timer != 0) break;
            it().step = runs;
            around_.play(swings);
            break;
        case runs:
            if (!ended()) break;
            it().count = 1;  // it was there once
            calm_down_again();
            if (--it().path_step != 0) break;
            it().step = stops;
            stand_ready();
            break;
        default:
            if (!ended()) break;
            it().more().own_30 = false;
            return end_attack();
    }
    if (it().step != stops && hovers()) hover_and_run();
}

void PirateRobot::hover_and_run() {
    const int way = way_to_opponent();
    if (it().level != 0 && it().count != 0)
        keep_away(0x5000);
    else if (it().step == runs)
        slow_down(16);
    else if (way < 0x1800)
        go_faster(-12, 0x240);
    else if (way < 0x2800)
        slow_down(64);
    else
        go_faster(36, 0x240);
    stir_ground(it().path_time++);
}

void PirateRobot::begin_to_shoot() {
    begin_attack(&PirateRobot::shoot, takes_aim);
    look_at_player();
    it().timer = in_16_bits(by_level(20, 12, 6, 4));
    it().path_step = static_cast<std::uint8_t>(by_level(6, 4, 2, 2));
    it().count = in_16_bits(by_level(48, 60, 68, 68));
    rise_if_it_hovers();
    show_anger();
}

void PirateRobot::send_bullet() {
    const int speed = chance(256) + 0x500;
    const auto angle = static_cast<std::size_t>(chance(32));
    const int across = engine::sine_wave()[angle + engine::full_turn / 4];
    const int down = engine::sine_wave()[angle];
    around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {40, -16}, .speed = {speed * across >> 14, speed * down >> 14}, .acceleration = {across >> 9, down >> 9}, .strike = 90}));
}

void PirateRobot::shoot() {
    do_not_sink();
    switch (it().step) {
        case takes_aim:
            if (!ended() || --it().timer != 0) break;
            it().step = shoots;
            it().flags.repeats = true;
            break;
        case shoots:
            if (it().level != 0) look_at_player();
            if (it().age == 16) send_bullet();
            if (--it().count != 0) break;
            it().step = has_shot;
            it().flags.repeats = false;
            stand_ready();
            calm_down_again();
            break;
        default:
            if (--it().path_step != 0) break;
            it().more().own_30 = false;
            return end_attack();
    }
    if (!hovers()) return;
    keep_away(0x7000);
    stir_ground(it().path_time++);
}

void PirateRobot::begin_flames() {
    begin_attack(&PirateRobot::send_flames, lights_flame);
    look_at_player();
    it().timer = in_16_bits(by_level(20, 12, 10, 10));
    it().path_step = static_cast<std::uint8_t>(by_level(6, 4, 2, 2));
    it().count = 64;
    show_anger();
}

void PirateRobot::send_flames() {
    const auto send = [this](FlameBall::Kind kind) {
        around_.make(std::make_unique<FlameBall>(around_, it(), FlameBall::Plan{.from = {44, -18}, .kind = kind, .strike = 63, .steepest = 32, .speed = 0x400}));
    };
    switch (it().step) {
        case lights_flame:
            if (!ended()) return;
            if (it().path_time == 0) {
                it().path_time = 1;
                around_.make(std::make_unique<MuzzleFlame>(around_, it(), MuzzleFlame::Plan{.from = {46, -20}, .step = lights_flame, .order = 15}));
            }
            if (--it().timer != 0) return;
            it().step = sends_flames;
            it().flags.repeats = true;
            return;
        case sends_flames:
            if ((it().age >> 4) % 4 == 0) {
                it().more().own_29 = !it().more().own_29;
                send(it().more().own_29 ? FlameBall::Kind::fire : FlameBall::Kind::other_fire);
                send(FlameBall::Kind::spark);
            }
            if (it().level != 0 || is_furious()) look_at_player();
            if (--it().count != 0) return;
            it().step = has_sent;
            it().flags.repeats = false;
            return calm_down_again();
        default:
            if (--it().path_step == 0) end_attack();
    }
}

void PirateRobot::begin_to_swing() {
    begin_attack(&PirateRobot::swing, lifts_blades);
    it().timer = in_16_bits(by_level(6, 4, 2, 2));
    it().path_step = static_cast<std::uint8_t>(by_level(8, 4, 2, 2));
    it().count = 32;
    strike(88);
    show_anger();
}

void PirateRobot::swing() {
    do_not_sink();
    switch (it().step) {
        case lifts_blades:
            if (!ended() || --it().timer != 0) return;
            it().step = turns_blades;
            it().flags.repeats = true;
            around_.play(swings);
            return;
        case turns_blades:
            if (--it().count != 0) return;
            it().step = lowers_blades;
            it().flags.repeats = false;
            return calm_down_again();
        default:
            if (--it().path_step == 0) end_attack();
    }
}

}  // namespace game
