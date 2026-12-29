#include "Game/Enemies/PilafsMachines/WalkerRobot.hpp"

#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
constexpr int leaps = 402;  // sounds
constexpr int crashes = 403;
}  // namespace

bool WalkerRobot::enter() {
    const engine::AnimationName picture{static_cast<std::uint16_t>(around_.data().figure("walker-robot", place().colour)), 0};
    if (!come({.looks = "walker-robot", .box = {-20, -20, 20, 35}, .first_hit_step = first_hit, .tiles = 120, .picture = picture})) return false;
    it().sprite.set_order(17);
    PlacedFlags& more = it().more();
    more.is_heavy = more.keeps_being_hit = more.is_machine = more.ends_in_own_way = more.unknown_14 = true;
    begin_in_talk(it().variant != 0 ? &WalkerRobot::leave_level : &WalkerRobot::wait_for_fight);
    return true;
}

void WalkerRobot::guard() {
    struct Shares {
        int jump, short_jump, flames;
    };
    const int number = chance(16);
    if (!stands()) return;
    if (forgets_hits()) forget_hits();
    const bool is_weak = it().level == 0;
    const Shares shares = distance_x() < 0x5000 ? (is_weak ? Shares{2, 5, 2} : Shares{5, 8, 2}) : (is_weak ? Shares{4, 0, 6} : Shares{6, 0, 6});
    const int what = pick(number, {shares.jump, shares.short_jump, shares.flames});
    if (what < 0) return;
    it().more().own_28 = true;
    what == 2 ? begin_flames() : begin_to_jump(what == 1);
}

void WalkerRobot::choose() {
    struct Shares {
        int hop, long_hop, hop_back, long_hop_back, dash, dash_back, jump, short_jump, flames, rocket;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x1800   ? Shares{0, 0, 2, 3, 2, 4, 1, 3, 1, 0}
                    : distance < 0x5000 ? Shares{0, 0, 2, 1, 0, 3, 3, 1, 5, 1}
                    : distance < 0x8c00 ? Shares{2, 1, 0, 0, 1, 0, 4, 0, 3, 5}
                                        : Shares{2, 2, 0, 0, 4, 0, 4, 0, 1, 3};
    const bool may_send_rocket = it().level != 0 || is_alone();
    if (!may_send_rocket || it().sprite.x < 8 || it().sprite.x > 232) {
        shares.dash += shares.rocket;
        shares.rocket = 0;
    }
    constexpr int dash_speed = 0x500;
    switch (pick(number, {shares.hop, shares.long_hop, shares.hop_back, shares.long_hop_back, shares.dash, shares.dash_back, shares.jump, shares.short_jump, shares.flames, shares.rocket})) {
        case 0: return begin_to_hop(1);
        case 1: return begin_to_hop(3);
        case 2: return begin_to_hop(-1);
        case 3: return begin_to_hop(-3);
        case 4: return begin_to_dash(dash_speed);
        case 5: return begin_to_dash(-dash_speed);
        case 6: return begin_to_jump(false);
        case 7: return begin_to_jump(true);
        case 8: return begin_flames();
        case 9: return begin_rocket();
        default: return;
    }
}

void WalkerRobot::begin_attack(void (WalkerRobot::*what)(), Step step) {
    start(what, step);
    look_at_player();
    it().flags.never_falls = false;
    it().set_speed(0, 0);
    it().more().stands_firm = true;
}

void WalkerRobot::begin_to_wait() {
    if (it().health <= 0) {
        begin_to_break(breaks);
        it().flags.never_falls = it().flags.goes_through = false;
        return;
    }
    start(&WalkerRobot::wait, stands_there);
    look_at_player();
    it().flags.repeats = true;
    it().flags.never_falls = false;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    if (!stands()) return;
    const bool goes_on_at_once = is_alone()        ? chance(2) != 0
                                 : it().level == 0 ? is_weakened() && chance(4) == 0
                                 : it().level == 1 ? chance(4) == 0
                                                   : chance(2) != 0;
    if (goes_on_at_once) choose();
}

void WalkerRobot::wait() {
    do_not_sink();
    if (--it().timer != 0) return;
    look_at_player();
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    choose();
}

void WalkerRobot::begin_to_hop(int times) {
    start(&WalkerRobot::hop, moves);
    look_at_player();
    it().flags.repeats = it().flags.never_falls = it().more().stands_firm = true;
    it().set_speed(it().ahead(times < 0 ? -208 : 0x100), 0);
    it().acceleration.y = -0x100;
    it().timer = in_16_bits(std::abs(times));
}

void WalkerRobot::hop() {
    it().acceleration.y = in_16_bits(std::min(it().acceleration.y + 16, 0));
    if (ended()) {
        if (--it().timer < 0) {
            it().flags.never_falls = false;
            it().flags.falls = true;
        }
        if (stands()) {
            it().speed.y = 0;
            it().more().stands_firm = false;
            return begin_to_wait();
        }
    }
    follow(around_.data().path("walker-robot-dash"));
}

void WalkerRobot::begin_to_dash(int speed) {
    start(&WalkerRobot::dash, moves);
    look_at_player();
    it().flags.repeats = it().flags.falls = it().more().stands_firm = true;
    it().set_speed(it().ahead(speed), 0);
    it().acceleration.y = -0x180;
}

void WalkerRobot::dash() {
    slow_down(40);
    it().acceleration.y = in_16_bits(std::min(it().acceleration.y + 42, 0));
    if (std::abs(it().speed.x) < 0x200 && stands()) {
        it().more().stands_firm = false;
        it().set_speed(0, 0);
        return begin_to_wait();
    }
    follow(around_.data().path("walker-robot-dash"));
}

void WalkerRobot::begin_to_shoot(void (WalkerRobot::*what)()) {
    begin_attack(what, opens);
    it().timer = in_16_bits(by_level(48, 40, 32, 32));
    if (what == &WalkerRobot::send_flames && !is_alone()) it().timer = in_16_bits(it().timer + 16);
    show_anger();
    if (is_furious()) it().timer = in_16_bits(it().timer >> 1);
    it().count = 16;
}

void WalkerRobot::end_shooting() {
    if (!ended() || --it().count >= 0) return;
    it().step = closes;
    it().flags.repeats = it().more().stands_firm = false;
    calm_down_again();
}

void WalkerRobot::begin_flames() {
    begin_to_shoot(&WalkerRobot::send_flames);
    it().more().own_29 = true;  // the muzzle is still dark
}

void WalkerRobot::send_flames() {
    const auto send = [this](FlameBall::Kind kind) {
        around_.make(std::make_unique<FlameBall>(around_, it(), FlameBall::Plan{.from = {8, -30}, .kind = kind, .strike = 63, .steepest = 96, .speed = 0x500, .flickers = true}));
    };
    switch (it().step) {
        case opens:
            if (!ended()) return;
            if (it().more().own_29) {
                it().more().own_29 = false;
                around_.make(std::make_unique<MuzzleFlame>(around_, it(), MuzzleFlame::Plan{.from = {10, -34}, .step = opens, .order = 16}));
            }
            if (--it().timer >= 0) return;
            it().step = WalkerRobot::Step::sends_flames;
            it().flags.repeats = true;
            return;
        case WalkerRobot::Step::sends_flames:
            if ((it().age >> 4) % 4 == 0) {
                it().more().own_29 = !it().more().own_29;
                send(it().more().own_29 ? FlameBall::Kind::fire : FlameBall::Kind::other_fire);
                send(FlameBall::Kind::spark);
            }
            return end_shooting();
        default:
            if (ended()) begin_to_wait();
    }
}

void WalkerRobot::send_rocket() {
    switch (it().step) {
        case opens:
            if (ended() && --it().timer < 0) it().step = sends_rocket;
            return;
        case sends_rocket:
            if (it().age == 464)
                around_.make(std::make_unique<Rocket>(around_, it(), Rocket::Plan{.from = {8, 12}, .speed = {by_level(0x290, 0x2a0, 0x2c0, 0x300), 0}, .acceleration = {by_level(32, 34, 38, 40), 0}, .strike = 100}));
            return end_shooting();
        default:
            if (ended()) begin_to_wait();
    }
}

void WalkerRobot::begin_to_jump(bool short_one) {
    begin_attack(&WalkerRobot::jump, crouches);
    it().timer = in_16_bits(by_level(64, 32, 24, 24));
    it().count = in_16_bits(short_one ? by_level(24, 16, 12, 12) : time_above() + chance(32));
    if (short_one) it().path_step = 1;
    it().path_time = static_cast<std::uint8_t>(by_level(24, 20, 18, 16));
    if (is_furious()) it().path_time = static_cast<std::uint8_t>(std::max(it().path_time >> 2, 1));
    show_anger();
    strike(65);
    around_.make(std::make_unique<WalkerRobotShadow>(around_, &it()));
    it().own_time = 0;  // how often it jumps again
    if (!short_one && is_strong()) it().own_time = in_16_bits(std::min(around_.tools().random.next() / 0x5555, 2));
}

void WalkerRobot::jump() {
    switch (it().step) {
        case crouches:
            if (!ended() || --it().path_time != 0) return;
            it().step = is_up;
            it().flags.never_falls = it().flags.goes_through = true;
            it().speed.y = -0xa00;
            around_.play(leaps);
            return;
        case is_up: return stay_above();
        case Step::comes_down: return come_down();
        case has_landed:
            if (--it().timer >= 0) return;
            it().step = gets_up;
            it().flags.repeats = it().more().stands_firm = false;
            return;
        default:
            if (ended()) begin_to_wait();
    }
}

void WalkerRobot::stay_above() {
    const int highest = by_level(-0x7800, -0x5a00, -0x4800, -0x4800);
    if (it().place.y < highest) {
        it().speed.y = 0;
        it().place.y = highest;
    }
    if (--it().count == 0) {
        it().step = Step::comes_down;
        it().set_speed(0, 0x800);
    } else if (it().path_step == 0 && it().place.y - 0x1400 < it().limits[1] * parts_of_pixel) {
        go_above_player();
    }
}

void WalkerRobot::go_above_player() {
    constexpr int near = 16;
    const int more = by_level(48, 56, 64, 64);
    if (std::abs((opponent().place.x - it().place.x) >> 8) < near) return slow_down(more);
    const bool looked_left = it().flags.looks_left;
    look_at_player();
    go_faster(more, is_alone() ? 0x300 : 0x220);
    it().flags.looks_left = looked_left;
}

void WalkerRobot::land() {
    around_.play(crashes);
    it().flags.repeats = false;
    around_.shake(7);
    dust_on_both_sides({-24, 35});
    for (const int x : {12, -12, 12, -12}) debris(around_, it(), {x, 35}, Debris::Kind::any_of_three, Debris::Start::flies_up);
}

void WalkerRobot::come_down() {
    if (!it().flags.goes_through && stands()) {
        land();
        if (it().own_time != 0) {
            --it().own_time;
            it().path_time = 4;
            it().count = in_16_bits(time_above());
            it().step = crouches;
            return;
        }
        it().step = has_landed;
        calm_down_again();
    }
    if (it().place.y - 0x2000 <= it().limits[1] * parts_of_pixel) return;
    it().flags.goes_through = false;
    it().contact = {};
}

bool WalkerRobotShadow::enter() {
    begin_as_shot();
    if (!give_picture(10, {132, 16}, InOrder{24})) return false;
    me().kind = ThingState::Kind::look;
    me().gravity = 64;
    me().fastest_fall = 0x680;
    ThingState::Flags& flags = me().flags;
    flags.goes_through = flags.no_hits = flags.is_still = flags.stays_when_far = true;
    return true;
}

void WalkerRobotShadow::behave() {
    const auto* const robot = static_cast<const PlacedState*>(owner());
    if (robot == nullptr) return me().vanish();
    me().place.x = robot->place.x;
    const int height = std::abs(robot->place.y - me().place.y) >> 8;
    me().sprite.variant = height < 120 ? 16 : height < 180 ? 15 : 14;
    if (robot->step < WalkerRobot::crouches || robot->step > WalkerRobot::comes_down) me().vanish();
}

}  // namespace game
