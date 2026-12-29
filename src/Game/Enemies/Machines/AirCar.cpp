#include "Game/Enemies/Machines/AirCar.hpp"

#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Shots.hpp"

#include <algorithm>
#include <cstdlib>

namespace game {

AirCar::Entry AirCar::entry() const {
    constexpr std::array<Entry, 8> entries{{{0, 0}, {-1, 0}, {0, 1}, {0, -1}, {-1, 1}, {-1, -1}, {1, 1}, {1, -1}}};
    return side() < 8 ? entries[static_cast<std::size_t>(side())] : Entry{};
}

bool AirCar::enter() {
    if (!appear({.name = "air-car", .tiles = 45, .box = {-10, -8, 10, 10}, .first_hit_step = 8})) return false;
    if (around_.level().flags.flies) it().health = 1;
    PlacedFlags& more = it().more();
    more.is_heavy = more.is_machine = more.ends_in_own_way = true;
    if (side() != 0) {
        take_place_beside_screen();
        begin_to_come();
    } else {
        begin_as_its_kind();
    }
    return true;
}

void AirCar::begin_as_its_kind() {
    if (it().variant == comes_near || it().variant == stays_near) return choose_near();
    if (it().variant != one_bomb && it().variant != many_bombs) return begin_to_wait();
    look_at_player();
    it().health = 1;
    it().more().own_30 = true;
    if (it().flags.looks_left) it().more().own_29 = true;
    begin_bomb_run();
}

void AirCar::choose_what_follows() { it().variant == comes_near || it().variant == stays_near ? choose_near() : choose(); }

void AirCar::choose() {
    const int number = chance(16);
    const int waits = !sees_opponent(0, -28, 200, 62) ? 14 : it().level != 0 ? 6 : 10;
    number < waits ? begin_to_wait() : begin_to_shoot();
}

void AirCar::choose_near() {
    struct Shares {
        int wait, shoot, up, down, ahead, back, far_ahead;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x2000   ? Shares{1, 1, 2, 2, 0, 7, 3}
                    : distance < 0x7800 ? Shares{1, 1, 2, 2, 0, 5, 5}
                    : distance < 0x9400 ? Shares{3, 4, 3, 3, 1, 2, 0}
                                        : Shares{1, 2, 2, 2, 8, 1, 0};
    if (sees_opponent(0, -28, 200, 62)) {
        --shares.wait;
        shares.shoot += 4;
    }
    if (it().contact.any()) shares.up += std::exchange(shares.shoot, 0);
    const int below = (it().place.y - opponent().place.y) >> 8;
    if (below < -16)
        shares.down += std::exchange(shares.up, 0);
    else if (below > 36)
        shares.up += std::exchange(shares.down, 0);
    if (does(&AirCar::shoot)) shares.wait += std::exchange(shares.shoot, 0);
    if (it().sprite.x <= 3 || it().sprite.x > 236) shares = {.wait = shares.wait, .shoot = 0, .up = 0, .down = 0, .ahead = 0, .back = 0, .far_ahead = 16};
    if (it().sprite.y <= 7)
        shares = {.wait = shares.wait, .shoot = 0, .up = 0, .down = 16, .ahead = 0, .back = 0, .far_ahead = 0};
    else if (it().sprite.y > 144)
        shares = {.wait = shares.wait, .shoot = 0, .up = 16, .down = 0, .ahead = 0, .back = 0, .far_ahead = 0};
    switch (pick(number, {shares.wait, shares.shoot, shares.up, shares.down, shares.ahead, shares.back, shares.far_ahead})) {
        case 0: return begin_to_wait();
        case 1: look_at_player(); return begin_to_shoot();
        case 2: return begin_to_climb(chance(2) != 0 ? 1 : 2);
        case 3: return begin_to_climb(chance(2) != 0 ? -1 : -2);
        case 4: return begin_to_move(1);
        case 5: return begin_to_move(-1);
        case 6: return begin_to_move(2);
        default: return;
    }
}

void AirCar::begin_in_air(void (AirCar::*what)()) {
    start(what, flies);
    it().flags.never_falls = it().flags.goes_through = true;
    it().set_speed(0, 0);
}

// With a level that flies
void AirCar::drift() {
    if (around_.level().flags.flies) it().speed.x = around_.level().flags.is_closed ? -128 : 160;
}

void AirCar::shoot_twice() {
    for (const std::int16_t x : {std::int16_t{8}, std::int16_t{24}})
        around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {x, 4}, .speed = {0x400, 0}, .acceleration = {}, .strike = 77}));
}

void AirCar::begin_to_wait() {
    if (it().health <= 0) return begin_to_break();
    begin_in_air(&AirCar::wait);
    recovers_ = &AirCar::begin_to_wait;
    it().flags.repeats = true;
    drift();
    look_at_player();
    it().timer = static_cast<std::int16_t>(by_level(64, 48, 28, 26));
}

void AirCar::wait() {
    drift();
    if (--it().timer != 0) return hover(3, 1);
    if (it().variant == looks_ahead || it().variant == comes_near || it().variant == stays_near) return choose_what_follows();
    begin_to_shoot();
}

void AirCar::take_place_beside_screen() {
    constexpr int left = -16;
    constexpr int right = 256;
    constexpr int above = -16;
    constexpr int below = 176;
    const Entry from = entry();
    const Body::Pair camera = around_.camera();
    if (from.x != 0) {
        it().place.x += ((from.x < 0 ? left : right) - ((it().place.x >> 8) - camera.x)) * parts_of_pixel;
        it().flags.looks_left = false;
    }
    if (from.y != 0) it().place.y += ((from.y < 0 ? above : below) - ((it().place.y >> 8) - camera.y)) * parts_of_pixel;
    if (it().flags.looks_left) it().more().own_29 = true;
}

void AirCar::begin_to_come() {
    if (it().health <= 0) return begin_to_break();
    begin_in_air(&AirCar::come);
    recovers_ = &AirCar::begin_to_come;
    it().flags.repeats = it().flags.stays_when_far = true;
    it().flags.looks_left = came_to_the_left();
    const Entry from = entry();
    if (from.x == 0) {
        it().speed.y = static_cast<std::int16_t>(from.y * -0x180);
    } else if (from.y == 0) {
        it().speed.x = 0x280;
    } else {
        // So that it gets there in 64 or 128 steps
        const int way = std::abs(it().place.x - (place().x + place().start_x) * parts_of_pixel) >> 6;
        it().speed.x = static_cast<std::int16_t>(way * -from.x);
        it().speed.y = static_cast<std::int16_t>((place().y * parts_of_pixel - it().place.y) >> (from.x < 0 || place().start_x != 0 ? 7 : 6));
    }
    if (it().flags.looks_left) it().speed.x = 0;
    around_.play(408);
}

// It slows down before its place
bool AirCar::has_arrived() {
    const bool flies = around_.level().flags.flies;
    const Entry from = entry();
    const int x = it().place.x >> 8;
    const int y = it().place.y >> 8;
    if (from.x == 0 && from.y == 0) return false;
    if (from.y == 0) {
        hover(3, 1);
        if (x <= place().x + (flies ? 36 : -32)) return false;
        slow_down(16);
        return it().speed.x == 0;
    }
    if (from.x == 0) {
        const bool is_near = from.y > 0 ? y < place().y + (flies ? 36 : -32) : y > place().y + (flies ? 36 : -36);
        if (!is_near) return false;
        sink_slower(12);
        return it().speed.y == 0;
    }
    const int goal = place().x + place().start_x;
    const auto is_beyond = [&](int column) { return from.x < 0 ? x > column : x < column; };
    if (is_beyond(goal + (from.x < 0 ? (flies ? 36 : -48) : (flies ? 16 : 48)))) slow_down(40);
    if (is_beyond(goal)) slow_down(160);
    if (from.y > 0 ? y < place().y + 24 : y > place().y - 24) sink_slower(12);
    return it().speed.x == 0 && it().speed.y == 0;
}

void AirCar::come() {
    constexpr int fires = 32;  // of the animation
    const ThingSprite& sprite = it().sprite;
    if (sprite.x >= 9 && sprite.x <= 231 && sprite.y > 8 && sprite.y <= 151) it().flags.stays_when_far = false;
    if ((place().flags & shoots_while_coming) != 0) {
        if (it().step == shoots) {
            if (it().age == fires) {
                it().flags.repeats = false;
                shoot_twice();
            }
            if (ended()) it().step = flies;
        } else if (it().count != 0) {
            --it().count;
        } else if (chance(16) == 0 && sees_opponent(0, -28, 200, 62)) {
            it().count = static_cast<std::int16_t>(by_level(20, 16, 12, 8));
            it().step = shoots;
        }
    }
    if (it().variant != passes_by && has_arrived()) it().timer = 1;
    if (it().timer == 0) return;
    it().flags.stays_when_far = false;
    begin_as_its_kind();
}

void AirCar::begin_to_leave() {
    if (it().health <= 0) return begin_to_break();
    begin_in_air(&AirCar::leave_screen);
    recovers_ = &AirCar::begin_to_leave;
    const Entry from = entry();
    it().flags.looks_left = came_to_the_left() != (from.x < 0 && from.y != 0);
    around_.play(408);
}

void AirCar::leave_screen() {
    constexpr int sinks_first = 0x140;  // of the animation
    const Entry from = entry();
    const auto faster_y = [this](int by, int fastest) { it().speed.y = static_cast<std::int16_t>(std::clamp(it().speed.y + by, -fastest, fastest)); };
    if (it().timer == 0) {
        if (from.y == 0) {
            it().timer = 1;
            return;
        }
        // It dips the other way before
        if (it().age > sinks_first)
            sink_slower(12);
        else
            faster_y(from.y * 8, 96);
        const int dips = from.y > 0 ? 1 : 4;
        if (it().step == dips && ended()) it().timer = 1;
        it().step = static_cast<std::uint8_t>(dips);
        return;
    }
    if (from.x != 0) go_faster(16, 0x280);
    if (from.x < 0 && from.y == 0) hover(3, 1);
    if (from.y != 0) faster_y(from.y > 0 ? -16 : 16, from.x == 0 ? 0x220 : 0x180);
}

void AirCar::begin_to_climb(int far) {
    begin_in_air(&AirCar::climb);
    look_at_player();
    it().count = static_cast<std::int16_t>(0x120 + std::abs(far) * 32);
    it().step = far < 0 ? sinks : climbs;
    it().path_time = far < 0;
    it().timer = static_cast<std::int16_t>(std::abs(far) * 28);
}

void AirCar::climb() {
    if (it().step == climbs) {
        it().speed.y = static_cast<std::int16_t>(std::max(it().speed.y - 16, -it().count));
        if (--it().timer == 0 || it().sprite.y <= 11) it().step = has_climbed;
    } else if (it().step == sinks) {
        it().speed.y = static_cast<std::int16_t>(std::min<int>(it().speed.y + 16, it().count));
        if (--it().timer == 0 || it().sprite.y > 142) it().step = has_sunk;
    } else if (it().step == has_climbed || it().step == has_sunk) {
        sink_slower(12);
        if (!ended()) return;
        it().speed.y = 0;
        it().step = flies;
        choose_what_follows();
    }
}

void AirCar::begin_to_move(int far) {
    begin_in_air(&AirCar::move_on);
    look_at_player();
    it().flags.repeats = true;
    it().count = static_cast<std::int16_t>(0x200 + std::abs(far) * 32);
    it().path_time = far < 0;
    it().timer = static_cast<std::int16_t>(std::abs(far) * 32);
}

void AirCar::move_on() {
    constexpr int most_from_place = 240;
    if (it().timer <= 7)
        slow_down(32);
    else
        go_faster(it().path_time != 0 ? -24 : 24, it().count);
    const int from_place = (it().place.x >> 8) - place().x;
    const bool goes_away = (from_place > most_from_place && it().speed.x > 0) || (from_place < -most_from_place && it().speed.x < 0);
    if ((place().flags & ThingPlace::much_stronger) == 0 && goes_away) it().timer = -1;
    if (--it().timer < 0) return choose_what_follows();
    hover(3, 1);
}

void AirCar::begin_to_shoot() {
    start(&AirCar::shoot, shoots);
    it().age = 0;
    it().flags.never_falls = true;
    it().set_speed(0, 0);
    drift();
}

void AirCar::shoot() {
    constexpr int fires = 32;  // of the animation
    constexpr int longest = 600;
    drift();
    if (it().age == fires) shoot_twice();
    if (!ended() || --it().timer >= 0) {
        ++it().own_time;
        return;
    }
    if (it().variant == looks_ahead) return begin_to_wait();
    if (it().variant == stays_near || (it().variant == comes_near && it().own_time <= longest)) return choose_near();
    side() != 0 ? begin_to_leave() : begin_to_wait();
}

void AirCar::begin_bomb_run() {
    if (it().health <= 0) return begin_to_break();
    it().health = 0;  // one hit is enough
    begin_in_air(&AirCar::run_and_bomb);
    it().flags.looks_left = came_to_the_left();
    it().flags.repeats = true;
    go(by_level(0x180, 0x200, 0x280, 0x300));
    recovers_ = &AirCar::begin_bomb_run;
    if (it().variant == many_bombs) it().timer = static_cast<std::int16_t>(chance(32));
}

void AirCar::run_and_bomb() {
    constexpr int near = 0x600;
    const bool is_above = it().place.y < opponent().place.y && it().sprite.x >= 9 && it().sprite.x <= 231;
    const auto drop = [this] { around_.make(std::make_unique<Bomb>(around_, it())); };
    if (it().variant == one_bomb) {
        if (it().timer == 0 && is_above && distance_x() < near) {
            drop();
            it().timer = 1;
        }
    } else if (++it().timer; is_above && it().timer % (it().level > 1 ? 32 : 64) == 0) {
        drop();
    }
    hover(3, 1);
}

void AirCar::begin_to_break() {
    start(&AirCar::break_up, breaks);
    it().flags.never_falls = it().flags.is_still = false;
    it().flags.falls = it().flags.goes_through = it().flags.no_hits = true;
    if (around_.level().flags.flies) it().speed.x = -0x100;
    set_weight(32, 0x1a0);
    it().timer = 32;
}

void AirCar::break_up() {
    if (it().timer % 16 == 0) flash_somewhere();
    if (it().timer % 8 == 0) it().shake_time = 8;
    if (--it().timer != 0) return;
    flash(around_, &it(), {72, 2});
    around_.play(505);
    it().flags.gone = true;
}

}  // namespace game
