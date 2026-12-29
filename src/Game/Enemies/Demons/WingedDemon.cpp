#include "Game/Enemies/Demons/WingedDemon.hpp"

#include "Game/Enemies/Demons/MouthRay.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

constexpr const char* furious = "winged-demon";  // these colours
constexpr int flies_off = 202;                   // sounds
constexpr int flies_fast = 501;
constexpr int vanishes_away = 405;

}  // namespace

bool WingedDemon::enter() {
    if (!come({.looks = "winged-demon", .box = {-12, -10, 12, 14}, .first_hit_step = 18, .tiles = 72, .picture = {145, 0}})) return false;
    it().more().keeps_being_hit = it().more().flies = it().more().ends_in_own_way = true;
    start(&WingedDemon::come_in, floats);
    it().flags.repeats = true;
    it().flags.looks_left = false;
    it().set_speed(0, 0);
    set_weight(0, 0);
    return true;
}

void WingedDemon::come_in() {
    if (talk_is_over()) {
        it().flags.looks_left = true;
        return begin_to_wait();
    }
    if (it().timer == 0 && cue() != 0) {
        ++it().timer;
        it().flags.looks_left = !it().flags.looks_left;
    } else if (it().timer == 1 && cue() > 1) {
        begin_to_wait();
    }
}

void WingedDemon::start_in_the_air(void (WingedDemon::*what)(), Step step, int fastest_fall) {
    set_weight(0, fastest_fall);
    start(what, step);
    look_at_player();
    it().flags.goes_through = false;
    it().flags.never_falls = true;
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
}

void WingedDemon::recover() {
    const bool was_flung = reaction() == Reaction::flung;
    keep_in_limits();
    if (it().health <= 0) return begin_to_end();
    start_in_the_air(&WingedDemon::get_up, recovers);
    it().flags.repeats = it().flags.no_hits = true;
    if (was_flung) return;
    it().flags.no_hits = false;
    choose();
}

void WingedDemon::get_up() {
    if (!ended()) return;
    it().flags.no_hits = false;
    choose();
}

void WingedDemon::guard() {
    Boss::guard();
    it().flags.never_falls = true;
    it().set_acceleration(0, 0);
}

void WingedDemon::choose() {
    struct Shares {
        int wait, approach, fly_back, fly_ahead, attack;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2a00   ? Shares{1, 3, 6, 0, 6}
                    : distance < 0x5000 ? Shares{4, 3, 3, 0, 6}
                    : distance < 0xa000 ? Shares{4, 3, 1, 3, 5}
                                        : Shares{2, 5, 0, 5, 4};
    if (distance < 0x2a00 && it().contact.wall_behind) std::swap(shares.fly_back, shares.fly_ahead);
    switch (pick(number, {shares.wait, shares.approach, shares.fly_back, shares.fly_ahead, shares.attack})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_approach();
        case 2: return begin_to_fly_back();
        case 3: return begin_to_fly_ahead();
        case 4: return choose_attack();
        default: return;
    }
}

void WingedDemon::choose_attack() {
    struct Shares {
        int strike, vanish, fly_across, shoot;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const Shares shares = distance < 0x2a00 ? Shares{5, 4, 3, 4} : distance < 0x6400 ? Shares{3, 6, 4, 3} : Shares{0, 5, 4, 7};
    switch (pick(number, {shares.strike, shares.vanish, shares.fly_across, shares.shoot})) {
        case 0: return begin_to_strike();
        case 1: return begin_to_vanish();
        case 2: return begin_to_fly_across();
        case 3: return begin_to_shoot();
        default: return;
    }
}

void WingedDemon::end_attack() {
    it().more().stands_firm = false;
    end_fury_if_due();
}

void WingedDemon::steer(const Steering& how) {
    const int distance = distance_x();
    if (distance < how.near)
        go_faster(-how.back, how.fastest_back);
    else if (distance < how.far)
        slow_down(how.slower);
    else
        go_faster(how.ahead, how.fastest_ahead);
}

void WingedDemon::begin_to_wait() {
    if (it().health <= 0) return begin_to_end();
    keep_in_limits();
    start_in_the_air(&WingedDemon::wait, floats);
    it().flags.repeats = true;
    it().timer = in_16_bits(by_level(56, 28, 28, 28));
    if (is_weakened()) it().timer >>= 1;
}

void WingedDemon::wait() {
    if (sees_opponent(-30, -50, 100, 92)) --it().timer;
    if (--it().timer < 0) choose();
}

void WingedDemon::begin_to_approach() {
    if (it().health <= 0) return begin_to_end();
    start_in_the_air(&WingedDemon::approach, floats);
    it().flags.repeats = true;
    it().timer = in_16_bits(63 - chance(128));  // so much nearer or further, and higher or lower
    it().count = in_16_bits(31 - chance(64));
    it().path_step = 48;
}

void WingedDemon::approach() {
    constexpr int fastest = 0x290;
    look_at_player();
    steer({.near = it().timer + 0x5000, .far = it().timer + 0x6000, .back = 24, .fastest_back = 0x280, .slower = 72, .ahead = 31, .fastest_ahead = 0x280});
    const int height = opponent().place.y - it().place.y;
    std::int16_t& up_or_down = it().acceleration.y;
    if (height < it().count - 16)
        up_or_down = in_16_bits(std::max(up_or_down - 72, -fastest));
    else if (height > it().count + 16)
        up_or_down = in_16_bits(std::min(up_or_down + 72, fastest));
    else
        up_or_down = in_16_bits(slowed(up_or_down, 104));
    if (--it().path_step == 0 || (it().speed.x == 0 && up_or_down == 0)) {
        up_or_down = 0;
        return choose();
    }
    if (it().path_step > 1 && sees_opponent(-30, -50, 100, 92)) --it().path_step;
    it().speed.y = in_16_bits(around_.data().hovering(it().path_time++ >> 2));
}

void WingedDemon::begin_to_fly_back() {
    start_in_the_air(&WingedDemon::go_on_flying, flies);
    it().flags.repeats = true;
    go(-0x500);
    it().timer = 8;
    around_.play(flies_off);
}

void WingedDemon::begin_to_fly_ahead() {
    start_in_the_air(&WingedDemon::go_on_flying, floats);
    it().flags.repeats = true;
    go(0x400);
    it().timer = 18;
}

void WingedDemon::go_on_flying() {
    if (--it().timer < 0) choose();
}

void WingedDemon::begin_to_strike() {
    start_in_the_air(&WingedDemon::strike_with_claws, strikes);
    it().timer = in_16_bits(by_level(16, 10, 8, 6));
    strike(116);
    if (is_furious()) it().more().stands_firm = true;
    show_fury_if_due(furious);
}

void WingedDemon::strike_with_claws() {
    constexpr int strikes_now = 192;
    if (it().step == ends_strike) {
        if (ended() && --it().timer < 0) choose();
        return;
    }
    if (it().age < strikes_now) {
        steer({.near = 0x1c00, .far = 0x2200, .back = 48, .fastest_back = 0x230, .slower = 72, .ahead = 12, .fastest_ahead = 0x130});
        const int height = opponent().place.y - it().place.y;
        if (height > 0x600)
            go_faster_down(16, 0x120);
        else if (height < -0x800)
            go_faster_down(-16, 0x120);
        else
            sink_slower(64);
    } else {
        it().set_speed(0, 0);
    }
    if (it().age == strikes_now) {
        it().more().stands_firm = true;
        around_.play(300);
    }
    if (!ended()) return;
    it().step = ends_strike;
    end_attack();
}

void WingedDemon::begin_to_vanish() {
    start_in_the_air(&WingedDemon::vanish_and_dive, vanishes, 0x400);
    it().count = in_16_bits(by_level(4, 2, 2, 2));
    strike(118);
    it().more().stands_firm = true;
    show_fury_if_due(furious);
    it().path_step = static_cast<std::uint8_t>(chance(16) + 12);
    around_.play(vanishes_away);
    if (is_weakened()) it().path_time = static_cast<std::uint8_t>(std::min(chance(4), 2));  // so often again
}

void WingedDemon::vanish_and_dive() {
    if (it().step == dives) {
        it().speed.y = 0x180;
        it().sprite.speed = 16;
        if (it().age >= 112) sink_slower(128);
    }
    if (it().step == comes_back && it().age == 16) around_.play(vanishes_away);
    if (!ended()) return;
    switch (it().step) {
        case vanishes:
            it().flags.hidden = it().flags.no_hits = true;
            it().flags.is_still = false;
            if (--it().path_step != 0) return;
            it().flags.hidden = it().flags.no_hits = false;
            it().step = comes_back;
            it().place = {opponent().place.x, opponent().place.y - 0x1800};
            keep_in_limits();
            it().age = 0;
            if (it().level != 0) it().sprite.speed = 24;
            return;
        case comes_back: it().step = waits_above; return;
        case waits_above:
            if (--it().timer >= 0) return;
            it().step = dives;
            return around_.play(301);
        case dives:
            it().speed.y = 0;
            if (it().path_time != 0) {
                --it().path_time;
                it().step = vanishes;
                it().path_step = static_cast<std::uint8_t>(chance(16) + 12);
                return;
            }
            end_attack();
            if (--it().count < 0) it().step = has_dived;
            return;
        default: return choose();
    }
}

void WingedDemon::begin_to_fly_across() {
    start_in_the_air(&WingedDemon::fly_across, flies);
    it().flags.goes_through = it().flags.no_hits = it().flags.repeats = true;
    go(-0x400);
    it().path_step = 3;  // so often across the screen
    strike(117);
    it().more().stands_firm = true;
    show_fury_if_due(furious);
    around_.play(flies_off);
}

void WingedDemon::wait_beside_screen() {
    const int height = opponent().place.y - it().place.y;
    if (height > 0x800)
        go_faster_down(40, 0x220);
    else if (height < -0x800)
        go_faster_down(-40, 0x220);
    else
        sink_slower(128);
    if (it().timer <= 0) {  // has not left the screen yet
        it().flags.is_still = false;
        go(-0x400);
        if (it().sprite.x < -16 || it().sprite.x > 256) {
            it().timer = 32;
            it().speed.x = 0;
        }
        if (it().timer == 0) return;
    }
    it().place.x = (around_.camera().x + (it().sprite.x < 120 ? -16 : 256)) * parts_of_pixel;
    look_at_player();
    if (--it().timer > 0) return;
    it().place.y = opponent().place.y;
    go(is_weakened() ? by_level(0x5a0, 0x740, 0x640, 0x680) : by_level(0x440, 0x680, 0x5b0, 0x680));
    it().speed.y = 0;
    it().acceleration.x = in_16_bits(it().ahead(16));
    it().step = flies_across_screen;
    it().flags.repeats = true;
    it().flags.no_hits = false;
    around_.play(flies_fast);
}

void WingedDemon::fly_across() {
    const bool to_the_left = it().flags.looks_left;
    const int x = it().sprite.x;
    switch (it().step) {
        case flies: return wait_beside_screen();
        case flies_across_screen:
            if (it().path_step == 0 && (to_the_left ? x < 200 : x > 40) && !sees_opponent(-16, -24, 64, 48)) {
                it().path_time = it().level != 0 ? 12 : 1;
                it().step = stops;
                around_.tools().sound.stop(flies_fast);
                return end_attack();
            }
            if (to_the_left ? x >= -16 : x <= 256) return;
            it().timer = 32;
            it().set_speed(0, 0);
            it().step = flies;
            it().flags.looks_left = !to_the_left;
            if (it().path_step != 0) --it().path_step;
            return;
        default:
            slow_down(128);
            sink_slower(128);
            if (it().speed.x != 0 || it().speed.y != 0 || ++it().path_time <= 18) return;
            it().more().stands_firm = false;
            it().flags.goes_through = false;
            keep_in_limits();
            it().level != 0 ? choose() : begin_to_wait();
    }
}

void WingedDemon::begin_to_shoot() {
    start_in_the_air(&WingedDemon::shoot, gets_ready, 0x400);
    it().count = in_16_bits(by_level(48, 64, 64, 64));
    it().timer = in_16_bits(by_level(24, 22, 18, 14));
    strike(116);
    it().more().stands_firm = true;
    show_fury_if_due(furious);
}

void WingedDemon::shoot() {
    if (it().step == shoots) {
        if (!ended()) return;
        it().more().stands_firm = false;
        if (--it().timer >= 0) return;
        it().timer = 0;
        it().step = rests;
        return end_attack();
    }
    if (it().step == rests) {
        if (++it().timer > 4) choose();
        return;
    }
    if (it().step == gets_ready && ended()) {
        it().step = aims;
        it().flags.repeats = true;
    }
    steer({.near = 0x7400, .far = 0x8000, .back = 64, .fastest_back = 0x2a0, .slower = 72, .ahead = 128, .fastest_ahead = 0x100});
    const int height = opponent().place.y - (it().place.y + 0x1000);
    if (height > 0x800)
        go_faster_down(64, 0x280);
    else if (height < -0x800)
        go_faster_down(-64, 0x280);
    else
        sink_slower(128);
    if (it().step != aims) return;
    if (it().speed.y == 0) --it().count;
    if (--it().count >= 0) return;
    it().set_speed(0, 0);
    it().step = shoots;
    it().flags.repeats = false;
    around_.make(std::make_unique<MouthRay>(around_, it(), is_weakened() || it().level != 0 ? 3 : 1, Body::Pair{4, -2}));
}

void WingedDemon::begin_to_end() {
    start(&WingedDemon::end, is_beaten);
    it().set_speed(0, 0);
    it().set_acceleration(0, 0);
    set_weight(0, 0);
    it().flags.no_hits = it().flags.looks_left = it().flags.repeats = true;
    it().flags.falls = false;
    count_beaten(it(), place(), around_);
    PlacedFlags& more = it().more();
    more.unknown_14 = more.is_machine = more.stands_firm = true;
    it().charge = 0;
}

// He flies to the place where the talk goes on, shoots once more and falls. `count`: how far it is
void WingedDemon::end() {
    if (it().count <= 1) {
        Body::Pair& place = it().place;
        place.y += place.y < 0xa000 ? 0xc0 : place.y > 0xa100 ? -0xc0 : 0;
        place.x += place.x < 0x1d000 ? 0x180 : place.x > 0x1d200 ? -0x180 : 0;
    }
    ++it().timer;
    const auto shake_every = [this](int steps) {
        if (it().timer % steps != 0) return false;
        it().shake_time = 8;
        return true;
    };
    switch (it().count) {
        case 0:
            shake_every(32);
            if (cue() == 0) return;
            if (follow(around_.data().path("winged-demon-end"))) {
                it().flags.repeats = true;
                ++it().count;
                it().path_step = it().path_time = 0;
            }
            if (it().step != shoots || it().charge != 0) return;
            it().charge = 1;
            around_.make(std::make_unique<MouthRay>(around_, it(), 3, Body::Pair{4, -2}));
            return;
        case 1:
            if (cue() > 1) {
                it().timer = 0;
                ++it().count;
                it().step = falls_down;
                set_weight(16, 0x280);
            }
            shake_every(16);
            return;
        case 2:
            if (shake_every(8)) around_.shake(1);
            if (it().timer != 80) return;
            around_.shake(7);
            around_.flash();
            flash(around_, &it(), {75, 0});
            around_.play(505);
            return it().vanish();
        default: return;
    }
}

}  // namespace game
