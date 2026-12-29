#include "Game/Enemies/Wilds/Bandit.hpp"

#include "Game/Levels/Ground.hpp"
#include "Game/Enemies/DroppedWeapon.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Shots.hpp"

namespace game {
namespace {
constexpr int swings = 502;  // sounds
constexpr int jumps_up = 200;
constexpr int comes_to_ground = 203;
}  // namespace

bool Bandit::enter() {
    if (!appear({.name = has_sword() ? "bandit" : "bandit-2", .tiles = 56, .box = {-8, -10, 8, 15}, .first_hit_step = 11})) return false;
    if (it().variant == comes_near)
        begin_to_approach();
    else
        begin_anew();
    return true;
}

void Bandit::drop_weapon() { around_.make(std::make_unique<DroppedWeapon>(around_, it(), has_sword() ? DroppedWeapon::Kind::sword : DroppedWeapon::Kind::pistol)); }

bool Bandit::can_attack() {
    const ThingState& other = opponent();
    if (it().sprite.x < 4 || it().sprite.x > 236) return false;
    if (it().level <= 1 && chance(2) != 0 && !other.flags.dashes) return false;
    const int width = !has_sword() ? 180 : other.flags.dashes ? 128 : 80;
    return other.shows_in((it().place.x >> 8) - (it().flags.looks_left ? width : 0), (it().place.y >> 8) - 60, width, 60);
}

void Bandit::attack() {
    has_come();
    const int number = chance(8);
    if (!has_sword()) return begin_to_shoot();
    struct Shares {
        int jump, slash, leap;
    };
    const auto shares = [&]() -> Shares {
        switch (it().level) {
            case 0: return {0, 8, 0};
            case 1:
            case 2: return {0, 4, 4};
            case 4: return {2, 3, 3};
            default: return distance_x() < 0x5000 ? Shares{1, 5, 2} : Shares{1, 2, 5};
        }
    }();
    switch (pick(number, {shares.jump, shares.slash, shares.leap})) {
        case 0: return begin_to_jump();
        case 1: return begin_to_slash();
        default: return get_ready();
    }
}

void Bandit::attack_in_time() {
    if (!is_time()) return;
    it().timer = 0;
    if (can_attack()) attack();
}

void Bandit::attack_sometimes() {
    if (!is_time()) return;
    it().timer = 0;
    if (chance(2) != 0 && can_attack()) attack();
}

void Bandit::begin_anew() {
    if (it().variant == paces) return begin_to_pace();
    if (it().variant == walks_about) return begin_to_walk();
    if (it().variant == comes_near) return begin_to_stalk();
    start(&Bandit::wait, waits);
    it().flags.repeats = true;
    it().speed.x = 0;
}

void Bandit::wait() {
    if (!stands()) return begin_to_fall();
    if (it().variant == watches && it().timer >= by_level(48, 24, 16, 8)) look_at_player();
    attack_sometimes();
}

void Bandit::begin_to_pace() {
    start(&Bandit::pace, goes);
    it().flags.repeats = true;
    it().timer = static_cast<std::int16_t>(chance(64));
    go(128);
}

// To and fro, and not over an edge
void Bandit::pace() {
    constexpr int one_way = 112;
    if (!stands()) return begin_to_fall();
    if (++it().count > one_way || it().contact.wall_ahead) {
        it().count = 0;
        turn_round();
    } else if (const int below = around_.ground_around(it()).ground_below(it().body()); below == Ground::left || below == Ground::right) {
        it().flags.looks_left = below == Ground::left;
        it().count = 0;
        go(128);
    }
    attack_in_time();
}

void Bandit::begin_to_walk() {
    start(&Bandit::walk, goes);
    it().flags.repeats = true;
    it().timer = static_cast<std::int16_t>(chance(64));
    go(by_level(160, 192, 224, 224));
}

void Bandit::walk() {
    if (!stands()) return begin_to_fall();
    if (it().contact.wall_ahead) turn_round();
    attack_sometimes();
}

void Bandit::begin_to_approach() {
    start(&Bandit::approach, goes);
    look_at_player();
    it().flags.repeats = true;
    go(0x160);
}

void Bandit::approach() {
    constexpr int longest = 90;
    if (!stands()) return begin_to_fall();
    if (it().contact.wall_ahead) turn_round();
    const bool is_seen = it().sprite.x >= 33 && it().sprite.x <= 207;
    if (is_seen && (distance_x() < (has_sword() ? 0x4000 : 0x6000) || ++it().count > longest)) return begin_to_stalk();
    attack_sometimes();
}

// Keeps a distance, which is another one each time
void Bandit::begin_to_stalk() {
    has_come();
    start(&Bandit::stalk, waits);
    it().flags.repeats = it().flags.ended = true;
    it().speed.x = 0;
    it().timer = static_cast<std::int16_t>(chance(32));
    it().count = static_cast<std::int16_t>(chance(32) + (has_sword() ? 40 : 48));
    look_at_player();
}

void Bandit::stride(Step step, int speed) {
    it().step = step;
    go(speed);
}

void Bandit::stalk() {
    if (!stands()) return begin_to_fall();
    if (it().contact.wall_ahead) turn_round();
    if (ended()) {
        it().flags.ended = false;
        look_at_player();
        const int speed = by_level(128, 176, 240, 272);
        const int distance = distance_x() >> 8;
        if (is_beside_screen())
            stride(goes, speed + 64);
        else if (distance - 4 < it().count)
            stride(goes_back, -speed);
        else
            stride(goes, speed);
    }
    attack_in_time();
}

void Bandit::begin_to_jump() {
    start(&Bandit::jump, crouches);
    it().speed.x = 0;
}

void Bandit::begin_to_fall() {
    start(&Bandit::jump, comes_down);
    it().flags.falls = true;
    it().speed.x = 0;
}

void Bandit::land() {
    it().set_speed(0, 0);
    it().step = has_landed;
}

void Bandit::jump() {
    switch (it().step) {
        case crouches:
            if (!ended()) return;
            it().step = jumps;
            go(0x2e0);
            it().speed.y = -0x360;
            it().flags.falls = true;
            around_.play(jumps_up);
            return;
        case jumps:
            it().flags.falls = it().flags.repeats = true;
            if (it().speed.y >= -0x40) return;
            it().flags.repeats = false;
            it().step = rises;
            return;
        case rises:
            if (stands()) return land();
            if (ended()) it().step = comes_down;
            return;
        case comes_down:
            if (!stands()) return;
            land();
            around_.play(comes_to_ground);
            return;
        default:
            it().flags.repeats = false;
            if (ended()) begin_anew();
    }
}

void Bandit::begin_to_slash() {
    start(&Bandit::slash, strikes);
    it().speed.x = 0;
    strike(32);
}

void Bandit::slash() {
    constexpr int runs = 0x160;  // of the animation
    constexpr int stops = 0x1c0;
    if (it().age == runs) {
        around_.play(swings);
        go(0x300);
    }
    if (it().age >= stops) it().speed.x = 0;
    if (ended()) end_slash();
}

void Bandit::get_ready() {
    start(&Bandit::begin_to_leap, takes_aim);
    it().flags.repeats = true;
    it().speed.x = 0;
}

void Bandit::begin_to_leap() {
    if (++it().timer <= 24) return;
    start(&Bandit::leap, strikes);
    strike(33);
}

void Bandit::leap() {
    constexpr int jumps_off = 0xc0;
    constexpr int slows_down = 0x180;
    if (stands()) it().set_speed(0, 0);
    if (it().age == jumps_off) {
        around_.play(swings);
        go(0x280);
        it().speed.y = -0x200;
        it().flags.falls = true;
    }
    if (it().age >= slows_down) slow_down(16);
    if (ended()) end_slash();
}

void Bandit::end_slash() {
    if (it().level != 0 && chance(2) != 0) {
        look_at_player();
        return attack();
    }
    start(&Bandit::step_back, goes_back);
    it().flags.repeats = true;
    go(-160);
    it().timer = 56;
}

void Bandit::step_back() {
    if (!stands()) return begin_to_fall();
    if (it().timer < 14) slow_down(8);
    if (--it().timer == 0 || it().contact.wall_behind) begin_anew();
}

void Bandit::begin_to_shoot() {
    start(&Bandit::shoot, takes_aim);
    it().speed.x = 0;
    it().timer = static_cast<std::int16_t>(by_level(16, 8, 1, 1));
    it().count = static_cast<std::int16_t>(by_level(32, 16, 8, 1));
}

void Bandit::shoot() {
    constexpr int fires = 0x130;
    if (it().step == takes_aim) {
        if (ended() && --it().timer == 0) it().step = strikes;
    } else if (it().step == strikes) {
        if (it().age == fires) around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {30, -2}, .speed = {0x300, 0}, .acceleration = {}, .strike = 34}));
        if (ended() && --it().count == 0) it().step = puts_away;
    } else if (ended()) {
        begin_anew();
    }
}

}  // namespace game
