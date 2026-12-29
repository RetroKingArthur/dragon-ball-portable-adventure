#include "Game/Enemies/Wilds/Bat.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Game/Things/PlayerState.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
constexpr int strike_number = 95;
constexpr int fastest_home = 0x1c0;
}  // namespace

bool Bat::enter() {
    if (!appear({.name = "bat", .tiles = 35, .box = {-10, -8, 10, 4}, .first_hit_step = 3})) return false;
    be_safe_at_first();
    begin_anew();
    return true;
}

void Bat::begin_anew() {
    if (it().variant == stays_near) return begin_to_stay_near();
    if (it().variant == stays_at_its_place) return begin_to_stay_at_place();
    constexpr int above = 16;
    begin_to(&Bat::dash, flies);
    it().acceleration.y = 0x100;
    it().place.y -= ((it().place.y >> 8) - around_.camera().y + above) * parts_of_pixel;
    it().more().stands_firm = true;
}

void Bat::begin_to(void (Bat::*what)(), Step step) {
    start(what, step);
    look_at_player();
    float_freely();
    it().set_speed(0, 0);
    it().acceleration.y = 0;
}

bool Bat::drift_to(int x, const Drift& how) {
    const int away = it().place.x - x * parts_of_pixel;
    if (std::abs(away) <= how.near * parts_of_pixel) {
        slow_down(how.slows_down);
        return true;
    }
    it().speed.x = static_cast<std::int16_t>(std::clamp(it().speed.x + (away > 0 ? -how.by : how.by), -how.fastest, how.fastest));
    return false;
}

bool Bat::sink_to(int y, int near, int by) {
    const int below = it().place.y - y * parts_of_pixel;
    const bool is_there = std::abs(below) <= near * parts_of_pixel;
    it().acceleration.y = static_cast<std::int16_t>(is_there ? 0 : below < 0 ? by : -by);
    return is_there;
}

// At his height it draws back and dashes past him

void Bat::begin_to_dash() {
    begin_to(&Bat::dash, flies);
    it().acceleration.y = it().place.y < opponent().place.y ? 0x100 : -0x100;
    it().more().stands_firm = true;
}

void Bat::dash() {
    if (it().step == strikes) {
        constexpr int behind = 0x3000;
        ends_strike_once_it_hit();
        const int past = it().ahead(it().place.x - opponent().place.x);
        if (it().variant != stays_near || past <= behind) return;
        it().more().stands_firm = false;
        return begin_to_stay_near();
    }
    if (std::abs(opponent().place.y - it().place.y) >> 8 < 8) it().acceleration.y = 0;
    hover();
    if (it().acceleration.y != 0) return;
    slow_down(10);
    if (it().timer == 0) {
        it().step = draws_back;
        go(-0x160);
    }
    if (++it().timer <= 24) return;
    it().step = strikes;
    it().speed.y = 0;
    go(by_level(0x400, 0x480, 0x500, 0x580));
    strike(strike_number);
}

void Bat::begin_to_stay_near() {
    begin_to(&Bat::stay_near, flies);
    it().timer = static_cast<std::int16_t>(31 - chance(64));
}

void Bat::stay_near() {
    constexpr int beside = 0x5200;
    constexpr int above = 0x3000;
    look_at_player();
    const auto& [x, y, width, height] = place().area;
    const bool has_left_area = width != 0 && !opponent().body().is_at(place().x + x, place().y + y, width, height);
    if (is_beside_screen() || has_left_area) {
        drift_to(place().x, {.near = 8, .by = 40, .fastest = fastest_home, .slows_down = 96});
    } else {
        const int away = (opponent().place.x - it().place.x - it().ahead(beside)) >> 8;
        if (std::abs(away) > 12)
            it().speed.x = static_cast<std::int16_t>(std::clamp(it().speed.x + (away > 0 ? 10 : -10), -0x1a0, 0x1a0));
        else
            slow_down(16);
    }
    const int below = (opponent().place.y - it().place.y - above) >> 8;
    const bool is_out_of_height = it().sprite.y < 0 || it().sprite.y > 160 || has_left_area;
    if (is_out_of_height)
        sink_to(place().y, 8, 0x100);
    else
        it().acceleration.y = static_cast<std::int16_t>(below > 8 ? 160 : below < -8 ? -160 : 0);
    hover();
    if (--it().timer >= 0) return;
    it().timer = static_cast<std::int16_t>(by_level(48, 32, 24, 20));
    if (chance(4) == 0) begin_to_dash();
}

void Bat::begin_to_stay_at_place() {
    begin_to(&Bat::stay_at_place, flies);
    it().timer = static_cast<std::int16_t>(31 - chance(64));
}

void Bat::stay_at_place() {
    look_at_player();
    drift_to(place().x, {.near = 0, .by = 10, .fastest = 0x1a0, .slows_down = 16});
    sink_to(place().y, 0, 128);
    hover();
    if (--it().timer >= 0) return;
    it().timer = static_cast<std::int16_t>(by_level(60, 48, 40, 36));
    if (chance(2) == 0 && sees_opponent(64, -64, 128, 128)) begin_to_swoop();
}

void Bat::begin_to_swoop() {
    begin_to(&Bat::swoop, draws_back);
    it().more().stands_firm = true;
    it().timer = 24;
    it().path_step = static_cast<std::uint8_t>(by_level(24, 18, 14, 8));
}

void Bat::swoop() {
    if (it().step == strikes) {
        ends_strike_once_it_hit();
        if (--it().timer >= 0) return;
        it().more().stands_firm = false;
        it().step = flies;
        it().flags.looks_left = it().place.x > place().x * parts_of_pixel;
    } else if (it().step == draws_back) {
        if (it().path_step == 0 || --it().path_step != 0) return;
        it().step = strikes;
        strike(strike_number);
        const auto pixels = [](int distance) { return static_cast<std::int16_t>(distance >> 8); };
        const int angle = engine::direction(pixels(opponent().place.x - it().place.x), pixels(opponent().place.y - it().place.y)) >> 6;
        fly_towards(angle + 16 - chance(32), by_level(0x380, 0x400, 0x500, 0x580));
    } else {
        const bool is_there_x = drift_to(place().x, {.near = 8, .by = 40, .fastest = fastest_home, .slows_down = 96});
        const bool is_there_y = sink_to(place().y, 8, 128);
        hover();
        if (is_there_x && is_there_y) begin_to_stay_at_place();
    }
}

}  // namespace game
