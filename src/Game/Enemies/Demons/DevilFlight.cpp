// The devil in the air: he jumps, flies, hovers and dives.
#include "Game/Enemies/Demons/Devil.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Game/Enemies/Demons/DevilRays.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int jumps_sound = 200;
constexpr int lands_sound = 203;
constexpr int swings_sound = 300;
constexpr int throws_sound = 306;
constexpr int flaps_sound = 410;

}  // namespace

void Devil::begin_to_jump(Then then) {
    start(&Devil::jump, crouches);
    look_at_player();
    it().path_time = static_cast<std::uint8_t>(then);
    show_his_fury();
}

void Devil::begin_to_fall() {
    start(&Devil::jump, falls);
    it().speed.y = 0;
    it().flags.falls = it().flags.repeats = true;
    it().more().stands_firm = false;
}

void Devil::jump() {
    const auto then = static_cast<Then>(it().path_time);
    switch (it().step) {
        case crouches:
            if (!ended()) return;
            it().set_speed(0, -0x480);
            it().contact = {};
            if (then == Then::comes_down_on_him) {
                const int fastest = by_level(0x260, 0x280, 0x2c0, 0x300);
                it().speed.x = in_16_bits(std::clamp((opponent().place.x - it().place.x) >> 5, -fastest, fastest));
            }
            it().flags.falls = it().flags.repeats = true;
            it().step = jumps;
            around_.play(jumps_sound);
            return;
        case jumps:
            if (it().speed.y <= -64) break;
            it().step = turns_over;
            it().flags.repeats = it().flags.ended = false;
            switch (then) {
                case Then::flies: return begin_to_fly();
                case Then::hovers: return begin_to_hover();
                case Then::dives: return begin_to_dive();
                case Then::comes_down_on_him: break;
            }
            break;
        case turns_over:
            if (!ended()) break;
            it().flags.repeats = true;
            it().step = falls;
            break;
        case lands:
            if (!ended()) return;
            it().more().stands_firm = false;
            end_his_fury();
            return choose();
        default: break;
    }
    if (is_below_his_place()) return begin_to_fly();
    if (!stands()) return;
    if (then == Then::comes_down_on_him) return begin_to_thrust();
    it().flags.repeats = false;
    it().step = lands;
    around_.play(lands_sound);
}

void Devil::begin_to_fly() {
    start(&Devil::fly, flaps);
    it().more().own_29 = true;
    it().timer = in_16_bits(by_level(24, 20, 18, 16));
    weigh_as_usual();
    end_his_fury();
}

void Devil::flap_again(int height) {
    if (!ended()) return;
    const bool is_low = is_below(-height);
    it().step = is_low ? flaps : falls;
    it().flags.repeats = !is_low;
    if (is_low) it().sprite.begin_again();
}

// To the other side of the player
void Devil::rush() {
    constexpr int behind_him = 0x1000;
    constexpr int near_limit = 48;
    go(0x400);
    const int x = it().place.x;
    const int his = opponent().place.x;
    if (it().flags.looks_left ? his - behind_him > x || x >> 8 < it().limits[0] + near_limit : his + behind_him < x || x >> 8 > it().limits[2] - near_limit) {
        it().path_time = 0;
        look_at_player();
    }
    flap_again(64);
}

void Devil::keep_away() {
    const int distance = distance_x();
    if (distance < 0x5000)
        go_faster(-32, 0x300);
    else if (distance < 0x6000)
        slow_down(64);
    else
        go_faster(8, 0x300);
}

void Devil::fly() {
    if (it().step == flaps && it().age == 96) {
        it().flags.falls = true;
        it().speed.y = -0x280;
        around_.play(flaps_sound);
    }
    if (it().path_time != 0) return rush();
    const int height = it().place.y >> 8;
    if (place().y - 48 > height && place().y - 64 < height && --it().timer < 0) {
        look_at_player();
        it().timer = in_16_bits(by_level(24, 20, 18, 16));
        return choose_in_the_air();
    }
    keep_away();
    flap_again(48);
}

void Devil::begin_to_hover() {
    set_weight(8, 96);
    start(&Devil::hover_and_throw, hovers);
    look_at_player();
    it().set_speed(0, -0x100);
    it().timer = in_16_bits(by_level(8, 4, 2, 2));
    it().more().stands_firm = true;
}

void Devil::hover_and_throw() {
    if (it().step == hovers) {
        if (it().level != 0) look_at_player();
        const int distance = distance_x();
        if (distance < 0x5800)
            go_faster(-8, 0x180);
        else if (distance < 0x6000)
            slow_down(64);
        else
            go_faster(16, 0x180);
        if (ended() && --it().timer == 0) it().step = throws_ray;
        return;
    }
    if (it().step != throws_ray) return;
    slow_down(64);
    if (it().age == 64) {
        around_.make(std::make_unique<SmallRay>(around_, it()));
        around_.play(throws_sound);
    }
    if (!ended()) return;
    it().more().stands_firm = false;
    end_his_fury();
    flies() ? begin_to_fly() : begin_to_wait();
}

void Devil::swing_back() {
    it().set_speed(it().ahead(-0x200), -0x280);
    strike(84);
}

void Devil::begin_to_dive() {
    set_weight(8, 96);
    start(&Devil::dive, is_about_to_dive);
    look_at_player();
    it().timer = in_16_bits(chance(2));
    it().more().stands_firm = true;
    it().flags.goes_through = true;
    swing_back();
    if (!is_furious()) choose_number_of_dives();
}

void Devil::choose_number_of_dives() {
    if (it().level == 0 && !is_weakened()) return;
    const int more = it().level == 0 ? chance(2) : is_weakened() ? chance(4) : std::min(around_.tools().random.next() / 0x5555, 2);
    it().path_time = static_cast<std::uint8_t>(more);
    if (more != 0) it().timer = 0;
}

void Devil::dive() {
    ends_strike_once_it_hit();
    keep_in_limits();
    switch (it().step) {
        case is_about_to_dive: {
            if (!ended()) return;
            it().step = dives;
            weigh_as_usual();
            const Body::Pair his = opponent().place;
            const int angle = engine::direction(in_16_bits((his.x - it().place.x) >> 8), in_16_bits((his.y - it().place.y) >> 8)) >> 6;
            const int down = it().flags.looks_left ? std::clamp(angle, 280, 416) : std::clamp(angle, 96, 232);
            const int speed = by_level(0x4c0, 0x500, 0x540, 0x580);
            fly_towards(down + 16 - chance(32), speed);
            around_.play(swings_sound);
            return;
        }
        case dives:
            if (!it().flags.has_struck && !is_below_his_place()) return;
            if (is_below_his_place()) it().timer = 0;
            it().step = rises_again;
            if (it().timer != 0) go(-0x320);
            it().speed.y = -0x420;
            it().flags.falls = true;
            weigh_as_usual();
            return end_his_fury();
        case rises_again:
            if (it().path_time != 0) {
                slow_down(32);
                if (!ended()) return;
                --it().path_time;
                it().flags.repeats = true;
                it().step = flaps;
                return set_weight(8, 96);
            }
            if (!ended()) return;
            it().flags.goes_through = false;
            it().more().stands_firm = false;
            return it().timer != 0 ? begin_to_fall() : begin_to_fly();
        case flaps:
            slow_down(64);
            look_at_player();
            if (place().y - 48 <= it().place.y >> 8) return;
            it().step = is_about_to_dive;
            return swing_back();
        default: return;
    }
}

}  // namespace game
