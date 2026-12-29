#include "Game/Enemies/Machines/Drone.hpp"

#include "Engine/Core/Maths/Numbers.hpp"
#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Shots.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {
namespace {
constexpr int most_from_place = 360;  // pixels
constexpr int quarter = engine::full_turn / 4;

// Straight ahead, or down from there
int aim(int angle, bool to_the_left) {
    if (to_the_left) return angle < 289 || angle >= 768 ? 288 : std::min(angle, 512);
    return angle >= 768 ? engine::full_turn : std::min(angle, 224);
}
}  // namespace

bool Drone::enter() {
    const bool has_room = appear({.name = "drone", .tiles = 20, .box = {-10, -8, 10, 10}, .first_hit_step = 3});
    it().sprite.set_order(9);
    it().sprite.flags.priority = 1;
    if (!has_room) return false;
    it().more().is_machine = it().more().ends_in_own_way = true;
    has_own_way() ? begin_own_way() : begin_to_come();
    if ((place().flags & safe_at_first) != 0) it().safe_time = 120;
    return true;
}

void Drone::recover() {
    if (has_own_way()) return begin_own_way();
    has_come_ ? begin_to_wait() : begin_to_come();
}

void Drone::choose() {
    struct Shares {
        int wait, go, shoot, dash;
    };
    constexpr int behind = 0x4000;
    const int number = chance(16);
    look_at_player();
    Shares shares{4, 8, 3, 1};
    // It does not dash when it would come to the edge of its space behind him
    const int goal = (opponent().place.x + it().ahead(behind)) >> 8;
    if (it().flags.looks_left ? goal <= it().limits[0] : goal >= it().limits[2]) shares = {4, 9, 3, 0};
    if (it().sprite.x < -8 || it().sprite.x > 248) shares = {0, 0, 3, shares.dash + shares.go + shares.wait};
    switch (pick(number, {shares.wait, shares.go, shares.shoot, shares.dash})) {
        case 0: return begin_to_wait();
        case 1: return it().variant == moves_about ? begin_to_move() : begin_to_circle();
        case 2: return begin_to_shoot();
        case 3: return begin_to_dash();
        default: return;
    }
}

void Drone::begin_to(void (Drone::*what)()) {
    start(what, flies);
    it().flags.repeats = it().flags.never_falls = it().flags.goes_through = true;
    it().set_speed(0, 0);
}

void Drone::begin_near(void (Drone::*what)()) {
    has_come_ = true;
    begin_to(what);
}

void Drone::begin_to_wait() {
    if (it().health <= 0) return begin_to_break();
    begin_near(&Drone::wait);
    it().set_acceleration(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(48, 40, 32, 26));
    it().count = 16;
}

void Drone::wait() {
    if (--it().timer == 0) {
        it().timer = static_cast<std::int16_t>(by_level(48, 40, 32, 26));
        return choose_what_follows();
    }
    it().speed.y = static_cast<std::int16_t>(around_.data().hovering(it().count++ >> 3));
}

namespace {
constexpr int above = 0x2000;  // the player
// So fast that it is there in 32 steps
std::int16_t speed_for(int distance) { return static_cast<std::int16_t>(std::clamp<int>(static_cast<std::int16_t>(distance >> 5), -0x500, 0x500)); }
}  // namespace

void Drone::begin_to_come() {
    if (it().health <= 0) return begin_to_break();
    begin_to(&Drone::come);
    it().speed.y = static_cast<std::int16_t>(opponent().place.y - above > it().place.y ? -128 : 128);
    it().path_time = static_cast<std::uint8_t>(chance(16) + 1);
    it().speed.x = speed_for(opponent().place.x - it().place.x);
    it().timer = static_cast<std::int16_t>(0x1000 - chance(0x2000));
    it().count = static_cast<std::int16_t>(0x1000 - chance(0x2000));
}

void Drone::come() {
    const int below = opponent().place.y - (it().place.y + above);
    look_at_player();
    if (it().path_time != 0 && --it().path_time == 0) it().speed.y = speed_for(below);
    if (distance_x() < it().timer + 0xac00) slow_down(48);
    if (std::abs(below) < it().count + 0x5000) sink_slower(16);
    if (it().speed.x == 0 && it().speed.y == 0) choose_what_follows();
}

void Drone::begin_to_circle() {
    begin_near(&Drone::circle);
    look_at_player();
    it().timer = static_cast<std::int16_t>(chance(8) + 8);
}

void Drone::circle() {
    constexpr int beside = 0x7000;
    fly_towards(it().own_time, it().level * 16 + 0x200);
    const int slower = place().extra[3] * 4;
    it().own_time = static_cast<std::int16_t>((it().own_time + (slower <= 27 ? 32 - slower : 4)) & (engine::full_turn - 1));
    if ((place().flags & stays_with_him) != 0) {
        const int from_place = (it().place.x >> 8) - place().x;
        const bool goes_left = std::abs(from_place) > most_from_place ? from_place > 0 : opponent().place.x - it().ahead(beside) < it().place.x;
        it().speed.x = static_cast<std::int16_t>(it().speed.x + (goes_left ? -64 : 64));
    }
    it().speed.y = static_cast<std::int16_t>(it().speed.y + (opponent().place.y - above < it().place.y ? -128 : 128));
    if (--it().timer >= 0) return;
    it().timer = static_cast<std::int16_t>(by_level(48, 40, 32, 26));
    choose_what_follows();
}

void Drone::begin_to_move() {
    constexpr int beside = 0x7000;
    begin_near(&Drone::move_on);
    look_at_player();
    const bool goes_left = opponent().place.x - it().ahead(beside) < it().place.x;
    const bool goes_up = opponent().place.y - above < it().place.y;
    // One of the four quarters of a circle
    const int first = goes_up ? (goes_left ? 2 : 3) : (goes_left ? 1 : 0);
    fly_towards(chance(quarter) + first * quarter, it().level * 16 + 0x300);
    const int from_place = (it().place.x >> 8) - place().x;
    if ((from_place > most_from_place && it().speed.x > 0) || (from_place < -most_from_place && it().speed.x < 0)) it().speed.x = static_cast<std::int16_t>(-it().speed.x);
    it().timer = static_cast<std::int16_t>(chance(8) + 4);
}

void Drone::move_on() {
    if (--it().timer < 0) choose_what_follows();
}

void Drone::begin_to_dash() {
    begin_near(&Drone::dash);
    look_at_player();
    go(0x600);
}

void Drone::dash() {
    constexpr int behind = 0x4000;
    constexpr int slower = 0x180;
    if (it().ahead(it().place.x - opponent().place.x) > behind) slow_down(slower);
    if (std::abs((it().place.x >> 8) - place().x) > most_from_place) slow_down(slower);
    if (it().speed.x != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(48, 40, 32, 26));
    choose_what_follows();
}

// `own_29`: it goes against the way it looks, or up
void Drone::begin_own_way() {
    if (it().health <= 0) return begin_to_break();
    const int way = it().more().own_29 ? -0x100 : 0x100;
    if (it().variant == goes_to_and_fro) {
        begin_to(&Drone::go_to_and_fro);
        go(way);
    } else if (it().variant == goes_up_and_down) {
        begin_to(&Drone::go_up_and_down);
        it().speed.y = static_cast<std::int16_t>(way);
    } else {
        begin_to(&Drone::stay);
    }
    it().timer = static_cast<std::int16_t>(by_level(60, 48, 40, 36) - chance(16));
}

namespace {
struct Way {
    int first;
    int last;
};
// Where it turns, in the finer unit
Way way_in(int place, int from, int size) {
    constexpr int usual = 36;
    const bool has_area = (from != 0 || size != 0) && size > 31;
    return has_area ? Way{(place + from) * parts_of_pixel, (place + from + size) * parts_of_pixel} : Way{(place - usual) * parts_of_pixel, (place + usual) * parts_of_pixel};
}
}  // namespace

void Drone::go_to_and_fro() {
    const Way way = way_in(place().x, place().area.x, place().area.width);
    const int x = std::clamp(it().place.x, way.first, way.last);
    if (x != it().place.x) {
        it().more().own_29 = (x == way.first) == it().flags.looks_left;
        it().place.x = x;
        it().speed.x = static_cast<std::int16_t>(-it().speed.x);
    }
    shoots_by_chance();
}

void Drone::go_up_and_down() {
    const Way way = way_in(place().y, place().area.y, place().area.height);
    const int y = std::clamp(it().place.y, way.first, way.last);
    if (y != it().place.y) {
        it().more().own_29 = y == way.last;
        it().place.y = y;
        it().speed.y = static_cast<std::int16_t>(-it().speed.y);
    }
    shoots_by_chance();
}

void Drone::stay() {
    if (!shoots_by_chance()) hover(3, 1);
}

// One time in three
bool Drone::shoots_by_chance() {
    if (--it().timer >= 0) return false;
    it().timer = static_cast<std::int16_t>(by_level(60, 48, 40, 36));
    if (around_.tools().random.next() > 0x5554) return false;
    begin_to_shoot();
    return true;
}

void Drone::begin_to_shoot() {
    start(&Drone::shoot, shoots_ahead);
    it().set_speed(0, 0);
    it().flags.never_falls = it().flags.goes_through = true;
    const auto pixels = [](int distance) { return static_cast<std::int16_t>(distance >> 8); };
    const int angle = aim(engine::direction(pixels(opponent().place.x - it().place.x), pixels(opponent().place.y - it().place.y)) >> 6, it().flags.looks_left);
    const bool is_ahead = angle <= 96 || (angle >= 416 && angle <= 512);
    it().step = is_ahead ? shoots_ahead : shoots_down;
    const int speed = it().level * 32 + 0x180;
    const auto at = static_cast<std::size_t>(angle & (engine::full_turn - 1));
    // The speed of the shot
    it().timer = static_cast<std::int16_t>(it().ahead(speed * engine::sine_wave()[at + quarter] >> 14));
    it().count = static_cast<std::int16_t>(speed * engine::sine_wave()[at] >> 14);
}

void Drone::shoot() {
    constexpr int fires = 32;  // of the animation
    if (it().age == fires) around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {4, 8}, .speed = {it().timer, it().count}, .acceleration = {}, .strike = 77}));
    if (it().age > by_level(0x7fff, 0x27f, 0x1df, 0x13f)) it().flags.ended = true;
    if (!ended()) return;
    if (has_own_way()) return begin_own_way();
    it().variant == moves_about ? begin_to_move() : begin_to_circle();
}

void Drone::begin_to_break() {
    begin_to(&Drone::break_up);
    it().flags.no_hits = true;
    set_weight(6, 128);
    it().shake_time = 8;
    it().timer = 42;
}

void Drone::break_up() {
    constexpr int begins_to_fall = 34;
    if (it().timer == begins_to_fall) {
        it().flags.never_falls = it().flags.is_still = false;
        it().flags.falls = true;
    }
    if ((it().timer & 7) == 0) it().shake_time = 8;
    if (it().timer < 0) {
        flash(around_, &it(), {72, 2});
        around_.play(505);
        it().flags.gone = true;
        return;
    }
    if (it().timer % 32 == 0) flash_somewhere();
    --it().timer;
}

}  // namespace game
