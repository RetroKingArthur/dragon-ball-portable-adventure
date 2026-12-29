#include "Game/Enemies/RedRibbon/GiantMissile.hpp"

#include "Game/Levels/PlacedThings.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"

#include <cstdlib>
#include <utility>

namespace game {
namespace {

constexpr int pictures = 143;
constexpr int flies_off = 400;  // sounds
constexpr int rushes = 300;
constexpr int highest_place = 47;  // on the screen
constexpr int lowest_place = 136;

}  // namespace

bool GiantMissile::enter() {
    if (!come({.looks = "giant-missile", .box = {-12, -10, 12, 14}, .first_hit_step = first_hit, .tiles = 72, .picture = {pictures, 0}})) return false;
    PlacedFlags& more = it().more();
    more.keeps_being_hit = more.is_heavy = more.ends_in_own_way = more.flies = true;
    take_up(&GiantMissile::come_in, hovers);
    return true;
}

void GiantMissile::take_up(void (GiantMissile::*what)(), Step step) {
    start(what, step);
    float_freely();
    it().flags.looks_left = false;
    it().set_speed(0, 0);
}

void GiantMissile::guard() {
    const bool first = chance(16) < 8;
    if (forgets_hits()) forget_hits();
    it().more().own_28 = true;
    if (is_open())
        first ? begin_to_charge() : begin_ray();
    else
        first ? begin_to_rush() : begin_to_ram();
}

void GiantMissile::go_to_column(int left, int right, Pace pace) {
    const int x = it().sprite.x;
    if (x >= left && x <= right) return slow_down(pace.slower);
    go_faster(x < left ? pace.faster : -pace.faster, pace.fastest);
}

void GiantMissile::go_to_height(int top, int bottom, Pace pace) {
    const int y = it().sprite.y;
    if (y >= top && y <= bottom) return sink_slower(pace.slower);
    go_faster_down(y < top ? pace.faster : -pace.faster, pace.fastest);
}

bool GiantMissile::go_to_column_of(int from, int near_enough, Pace pace) {
    const int away = opponent().place.x - (it().place.x + from);
    if (std::abs(away) <= near_enough) {
        slow_down(pace.slower);
        return false;
    }
    go_faster(away < 0 ? -pace.faster : pace.faster, pace.fastest);
    return true;
}

bool GiantMissile::go_to_height_of(int near_enough, Pace pace) {
    const int away = opponent().place.y - it().place.y;
    if (std::abs(away) <= near_enough) {
        sink_slower(pace.slower);
        return false;
    }
    go_faster_down(away < 0 ? -pace.faster : pace.faster, pace.fastest);
    return true;
}

void GiantMissile::come_in() {
    if (talk_is_over()) return begin_right_here({0xd000, 0x8800});
    if (it().timer == 2) {
        if (cue() > 2) recover();
        return;
    }
    if (cue() <= it().timer || !follow(around_.data().path(it().timer == 0 ? "giant-missile-intro" : "giant-missile-intro-2"))) return;
    ++it().timer;
    it().path_step = it().path_time = 0;
    it().flags.repeats = true;
}

// Where it is on the screen says what it can do
void GiantMissile::choose() {
    struct Shares {
        int wander = 0, wait = 0, up = 0, down = 0, far_up = 0, far_down = 0, rush = 0, ram = 0;
    };
    constexpr int near = 0x3c00;
    const int number = chance(16);
    const int below = opponent().place.y - it().place.y;
    const int x = it().sprite.x;
    const int y = it().sprite.y;
    Shares shares = distance_x() < near ? Shares{4, 0, 3, 3, 2, 2, 1, 2} : Shares{2, 5, 2, 2, 2, 2, 1, 0};
    if (x < 120)
        shares = {.wander = 16};
    else if (x < 160)
        shares.wander = 8;
    if (x > 208) {
        shares.wait += std::exchange(shares.wander, 0);
        shares.ram += std::exchange(shares.rush, 0);
    }
    if (y <= highest_place) {
        shares = {.far_down = 16};
    } else if (y > lowest_place) {
        shares = {.far_up = 16};
    } else if (y < 64 || (below < 0 && below > -near)) {
        shares.down += std::exchange(shares.up, 0);
        shares.far_down += std::exchange(shares.far_up, 0);
    } else if (y > 112 || (below >= 0 && below < near)) {
        shares.up += std::exchange(shares.down, 0);
        shares.far_up += std::exchange(shares.far_down, 0);
    }
    switch (pick(number, {shares.wander, shares.wait, shares.up, shares.down, shares.far_up, shares.far_down, shares.rush, shares.ram})) {
        case 0: return begin_to_wander();
        case 1: return begin_to_wait();
        case 2: return begin_to_change_height(-1);
        case 3: return begin_to_change_height(1);
        case 4: return begin_to_change_height(-2);
        case 5: return begin_to_change_height(2);
        case 6: return begin_to_rush();
        case 7: return begin_to_ram();
        default: return;
    }
}

void GiantMissile::choose_attack() {
    const int number = chance(16);
    switch (distance_x() < 0x3c00 ? pick(number, {6, 5, 5}) : pick(number, {10, 3, 3})) {
        case 0: return begin_to_return();
        case 1: return begin_to_charge();
        case 2: return begin_ray();
        default: return;
    }
}

void GiantMissile::go_on_after_attack() {
    it().acceleration.y = 0;
    it().level != 0 ? choose_attack() : begin_to_return();
}

void GiantMissile::begin_to_wait() {
    if (it().health <= 0) return begin_breaking();
    if (is_weakened()) return begin_to_lose_hull();
    take_up(&GiantMissile::wait, hovers);
    it().set_acceleration(0, 0);
    it().timer = in_16_bits(by_level(16, 12, 12, 8));
    const bool goes_on_at_once = it().level == 0 ? chance(4) == 0 : it().level == 1 ? chance(2) == 0 : chance(2) != 0;
    if (goes_on_at_once) choose();
}

void GiantMissile::wait() {
    if (--it().timer < 0) {
        it().timer = in_16_bits(by_level(16, 12, 12, 8));
        return choose();
    }
    hover();
}

void GiantMissile::begin_to_wander() {
    take_up(&GiantMissile::wander, is_open() ? hovers_open : hovers);
    it().acceleration.y = 0;
    it().timer = 24;
}

void GiantMissile::wander() {
    if (it().sprite.y <= highest_place) it().acceleration.y = 224;
    if (it().sprite.y > lowest_place) it().acceleration.y = -224;
    if (--it().timer < 0) {
        it().acceleration.y = 0;
        return is_open() ? choose_attack() : choose();
    }
    if (is_open() && it().sprite.x > 256) it().speed.x = 0;
    it().timer < 8 ? slow_down(40) : go_faster(56, 0x320);
    hover();
}

void GiantMissile::begin_to_change_height(int way) {
    take_up(&GiantMissile::change_height, hovers);
    it().acceleration.y = way >= 0 ? 0x1d0 : -0x1d0;
    it().count = in_16_bits(way);
    it().timer = in_16_bits(std::abs(way) * 4 + 10);
}

void GiantMissile::change_height() {
    const bool goes_up = it().acceleration.y < 0;
    if ((goes_up && it().sprite.y <= highest_place) || (it().acceleration.y > 0 && it().sprite.y > lowest_place)) it().timer = 0;
    if (it().sprite.x < 120) it().path_time = 12;
    if (it().path_time != 0) {
        --it().path_time;
        go_faster(56, 800);
    } else {
        slow_down(40);
    }
    if (--it().timer < 0) {
        it().acceleration.y = 0;
        return choose();
    }
    hover();
}

void GiantMissile::begin_to_rush() {
    take_up(&GiantMissile::rush, hovers);
    it().acceleration.y = 0;
    show_anger();
    it().more().stands_firm = true;
}

// Out of the picture to the right, and back into it
void GiantMissile::rush() {
    if (it().sprite.y <= highest_place) it().acceleration.y = 0x100;
    if (it().sprite.y > lowest_place) it().acceleration.y = -0x100;
    if (it().timer == 0) {
        go_faster(120, 0x440);
        if (it().sprite.x > 260) {
            it().timer = 1;
            end_fury_if_due();
        }
    } else {
        slow_down(40);
        if (it().sprite.x < 256) {
            it().acceleration.y = 0;
            it().more().stands_firm = false;
            return choose();
        }
    }
    hover();
}

void GiantMissile::begin_to_ram() {
    take_up(&GiantMissile::ram, hovers);
    it().acceleration.y = 0;
    it().timer = 8;
    if (is_furious()) it().more().stands_firm = true;
    show_anger();
    strike(92);
}

void GiantMissile::ram() {
    constexpr Pace pace{56, 0x340, 104};
    constexpr int near_enough = 0x1000;
    if (it().step == rams) {
        if (--it().timer < 0) slow_down(104);
        if (it().speed.x != 0) return;
        it().more().stands_firm = false;
        end_fury_if_due();
        return begin_to_wander();
    }
    if (it().path_step == 0) {
        const bool goes_across = go_to_column_of(0x2400, near_enough, pace);
        const bool goes_down = go_to_height_of(near_enough, pace);
        if (!goes_across && !goes_down) ++it().path_time;
        if (it().path_time > 12) {
            ++it().path_step;
            it().set_speed(0, 0);
            it().step = is_ready_to_ram;
        }
    } else {
        ++it().path_step;
    }
    if (it().path_step <= by_level(16, 14, 10, 10)) return;
    around_.play(rushes);
    it().step = rams;
    it().speed.x = in_16_bits(by_level(0x500, 0x600, 0x680, 0x680));
}

bool GiantMissile::goes_to_middle() {
    constexpr Pace pace{24, 0x200, 64};
    go_to_column(176, 184, pace);
    go_to_height(76, 84, pace);
    return it().speed.x != 0 || it().speed.y != 0;
}

// False until it is over
bool GiantMissile::bursts() {
    if (it().timer == 0) {
        flash(around_, &it(), {73, 0});
        around_.shake(3);
        around_.play(flies_off);
    }
    return ++it().timer == 4;
}

void GiantMissile::begin_to_lose_hull() {
    flicker(around_, it(), around_.data().flicker("giant-missile-2"), ColourFlicker::Kind::until_stopped);
    take_up(&GiantMissile::lose_hull, hovers);
    it().flags.no_hits = true;
    it().defence = static_cast<std::int8_t>(it().defence + 4);
    it().set_acceleration(0, 0);
    around_.level_speed() = 0;
    around_.placed_things().stop();
}

void GiantMissile::lose_hull() {
    if (it().step == hovers) {
        if (goes_to_middle()) return;
        stop_flicker(around_, it());
        it().flags.repeats = false;
        it().step = loses_hull;
        return;
    }
    if (it().step != loses_hull || !ended() || !bursts()) return;
    it().first_hit_step = first_hit_when_open;
    it().flags.no_hits = false;
    it().more().own_29 = true;
    begin_to_return();
    around_.level_speed() = 2;
}

void GiantMissile::begin_breaking() {
    flicker(around_, it(), around_.data().flicker("giant-missile-2"), ColourFlicker::Kind::until_stopped);
    take_up(&GiantMissile::break_apart, is_open() ? breaks_open : hovers);
    it().set_acceleration(0, 0);
    it().flags.no_hits = true;
    it().flags.is_still = false;
    it().more().unknown_14 = true;
    around_.level_speed() = 0;
}

void GiantMissile::break_apart() {
    constexpr int palettes = 15;
    switch (it().step) {
        case hovers:
        case breaks_open:
            if (it().path_step == 0) {
                if (goes_to_middle()) return;
                stop_flicker(around_, it());
                it().flags.repeats = false;
                it().path_step = 1;
            } else if (bursts()) {
                around_.pictures().load_colours({pictures, 4}, it().sprite.palette & palettes);
                it().step = falls_down;
                it().flags.repeats = false;
            }
            return;
        case is_gone: return;
        default: break;
    }
    ++it().timer;
    if (it().timer == 90) {
        it().flags.never_falls = false;
        it().flags.falls = it().flags.repeats = true;
    }
    if (it().timer == 122) {
        count_beaten(it(), place(), around_);
        it().step = is_gone;
    }
}

}  // namespace game
