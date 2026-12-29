#include "Game/Enemies/RedRibbon/Soldier.hpp"

#include "Game/Levels/Ground.hpp"
#include "Game/Enemies/DroppedWeapon.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Shots.hpp"

#include <cstdlib>

namespace game {

bool Soldier::enter() {
    const bool is_first_kind = is(PlacedKind::soldier);
    set_up();
    use_looks(is_first_kind ? "soldier" : "soldier-2");
    look_at_player();
    it().set_box({-8, -12, 8, 19});
    it().first_hit_step = 13;
    const int figure = !is_first_kind && place().colour == 0 ? 94 : around_.data().figure("soldier", place().colour);
    if (!give_picture(42, {static_cast<std::uint16_t>(figure), 0})) return false;
    it().more().own_31 = has(ThingPlace::much_stronger);
    switch (it().variant) {
        case comes_near: begin_to_approach(); break;
        case stays:
        case watches: begin_to_wait(); break;
        case throws_and_flees:
            it().health = 10;
            leave_something();
            throw_or_walk();
            break;
        default: choose();
    }
    return true;
}

void Soldier::drop_weapon() { around_.make(std::make_unique<DroppedWeapon>(around_, it(), DroppedWeapon::Kind::gun)); }

bool Soldier::is_weak() {
    const int whole = around_.data().health(place().kind, around_.level().difficulty);
    return it().health <= whole >> 1 && !has(ThingPlace::much_stronger);
}

void Soldier::attack() {
    struct Shares {
        int shoot, rush, throws;
    };
    const int number = chance(16);
    const int distance = distance_x();
    const bool is_near = distance < 0x2c00;
    const bool is_not_far = distance < 0x7800;
    Shares shares{16, 0, 0};
    if (has(only_throws)) shares = {0, 0, 16};
    if (has(only_rushes)) shares = {0, shares.shoot, shares.throws};
    if (has(also_throws) && has(also_rushes)) {
        shares = is_near ? Shares{2, 12, 2} : is_not_far ? Shares{5, 2, 9} : Shares{10, 1, 5};
    } else if (has(also_throws)) {
        shares = {is_not_far ? 6 : 10, shares.rush, is_not_far ? 10 : 6};
    } else if (has(also_rushes)) {
        shares = {is_near ? 6 : 12, is_near ? 10 : 4, shares.throws};
    }
    if (throws_first()) {
        it().more().own_31 = false;
        shares = {0, 0, 16};
    }
    switch (pick(number, {shares.shoot, shares.rush, shares.throws})) {
        case 0: return begin_to_shoot();
        case 1: return begin_to_rush();
        case 2: return begin_to_throw();
        default: return;
    }
}

void Soldier::choose() {
    switch (pick(chance(16), {3, 5, 2, 4, 2})) {
        case 0: return begin_to_wait();
        case 1: return begin_to_look_around();
        case 2: return attack();
        case 3: look_home(); return begin_to_walk(1);
        default: look_home(); return begin_to_walk(2);
    }
}

void Soldier::choose_near() {
    struct Shares {
        int flee, wait, look, attack, run, walk, back;
    };
    const int number = chance(16);
    const int distance = distance_x();
    look_at_player();
    const int more = has(throws_from_edge) ? 30 * parts_of_pixel : 0;
    Shares shares = [&]() -> Shares {
        if (has(only_rushes) && !has(only_throws | also_throws | also_rushes)) {
            if (distance < 0x2c00) return is_weak() ? Shares{2, 4, 0, 6, 0, 1, 3} : Shares{0, 4, 0, 6, 0, 3, 3};
            return distance < 0x5800 ? Shares{0, 4, 2, 4, 0, 4, 2} : Shares{0, 2, 2, 0, 0, 10, 0};
        }
        const bool rushes_too = has(also_rushes);
        if (distance < more + 0x5800) {
            Shares now{0, 3, 2, 0, 0, 1, 10};
            if (rushes_too) now = distance < more + 0x2c00 ? Shares{0, 4, 0, 7, 0, 2, 3} : Shares{0, 3, 2, 3, 0, 4, 4};
            if (is_weak()) {
                now.back -= 3;
                now.flee = 3;
            }
            return now;
        }
        if (distance < more + 0x6c00) return rushes_too ? Shares{0, 6, 1, 4, 0, 3, 2} : Shares{0, 8, 1, 4, 0, 1, 2};
        return {0, 2, 2, 2, 0, 10, 0};
    }();
    if (is_beside_screen()) shares = {shares.flee, 0, 0, shares.attack, shares.back, shares.walk + shares.wait + shares.look, 0};
    switch (pick(number, {shares.flee, shares.wait, shares.look, shares.attack, shares.run, shares.walk, shares.back})) {
        case 0: return begin_to_flee();
        case 1: return begin_to_wait();
        case 2: return begin_to_look_around();
        case 3: return attack();
        case 4: return begin_to_walk(4);
        case 5: return begin_to_walk(1);
        case 6: return begin_to_walk(-1);
        default: return;
    }
}

void Soldier::choose_what_follows() {
    if (it().variant != comes_near) return choose();
    if (it().more().own_28) return choose_near();
    begin_to_approach();
}

// From the edge of the screen he only comes nearer
void Soldier::throw_or_walk() {
    look_at_player();
    const int more = has(throws_from_edge) ? 24 : 0;
    if (it().sprite.x < 208 + more && it().sprite.x > 32 - more) return begin_to_throw();
    begin_to_walk(1);
}

void Soldier::begin_to_wait() {
    if (flees()) return begin_to_flee();
    start(&Soldier::wait, waits);
    it().flags.repeats = true;
    it().speed.x = 0;
    if (stands()) it().speed.y = 0;
    it().timer = static_cast<std::int16_t>(by_level(28, 28, 14, 14));
    if (it().variant == throws_and_flees) begin_to_flee();
}

void Soldier::wait() {
    if (!stands()) return begin_to_fall();
    if ((it().timer & 15) == 0 && (it().level > 1 || (it().variant >= stays && chance(4) == 0)) && sees_player()) return attack();
    if (--it().timer >= 0) return;
    if (it().variant == watches) look_at_player();
    it().timer = static_cast<std::int16_t>(by_level(28, 28, 14, 14));
    if (it().variant == stays || it().variant == watches) return begin_to_wait();
    choose_what_follows();
}

void Soldier::begin_to_look_around() {
    start(&Soldier::look_around, looks);
    it().flags.repeats = true;
    it().set_speed(0, 0);
}

void Soldier::look_around() {
    if (!stands()) return begin_to_fall();
    it().speed.y = 0;
    ++it().timer;
    // In a part of the picture he looks behind himself
    const bool looks_behind = it().age >= 0x371 && it().age <= 0x72f;
    if (looks_behind) it().flags.looks_left = !it().flags.looks_left;
    if (wants_to_attack(it().timer, 15)) return attack();
    if (looks_behind) it().flags.looks_left = !it().flags.looks_left;
    if (!ended()) return;
    if (it().variant == watches) look_at_player();
    if (it().variant == stays || it().variant == watches) return begin_to_wait();
    choose_what_follows();
}

void Soldier::begin_to_walk(int times) {
    const bool back = times < 0;
    const bool runs = times > 1;
    start(&Soldier::walk, back ? goes_back : goes);
    it().sprite.begin_again();
    it().speed.y = 0;
    go(back ? by_level(-128, -144, -160, -176) : by_level(176, 160, 192, 224) + (runs ? 192 : 0));
    if (runs) it().sprite.speed = 32;
    it().timer = static_cast<std::int16_t>(std::abs(times));
    if (it().timer > 1) it().flags.repeats = true;
}

void Soldier::walk() {
    if (!stands()) return begin_to_fall();
    it().speed.y = 0;
    const bool throws = it().variant == throws_and_flees;
    if (it().step == goes && !throws && (it().count & (it().level != 0 ? 15 : 31)) == 0 && chance(2) != 0 && sees_player()) return attack();
    ++it().count;
    if (it().contact.wall_ahead) turn_round();
    if (!throws)
        if (const int below = around_.ground_around(it()).ground_below(it().body()); below == Ground::left || below == Ground::right) {
            it().step = goes;
            it().flags.looks_left = below == Ground::left;
            go(by_level(176, 160, 192, 224));
        }
    if (!ended()) return;
    if (--it().timer <= 0) {
        if (throws) return throw_or_walk();
        return choose_what_follows();
    }
    if (it().timer == 1) it().flags.repeats = false;
}

void Soldier::begin_to_approach() {
    start(&Soldier::approach, goes);
    look_at_player();
    it().flags.repeats = true;
    go(0x1a0);
    it().sprite.speed = 24;
    it().count = static_cast<std::int16_t>(0x7000 - chance(0x2000));
}

void Soldier::approach() {
    constexpr int longest = 90;
    if (stands()) {
        it().speed.y = 0;
        look_at_player();
        go(0x1a0);
        it().step = goes;
        it().sprite.speed = 24;
    } else {
        it().speed.x = 0;
        it().step = falls;
        it().sprite.speed = 16;
    }
    if (it().sprite.x < 1 || it().sprite.x > 239) {
        if (it().contact.wall_ahead) turn_round();
        return;
    }
    if (wants_to_attack(it().timer, 15)) {
        has_come();
        return attack();
    }
    if (distance_x() >= it().count && ++it().timer <= longest) return;
    has_come();
    begin_to_wait();
}

void Soldier::begin_to_fall() {
    start(&Soldier::fall, falls);
    it().flags.repeats = it().flags.falls = true;
    it().set_speed(0, 0);
}

void Soldier::fall() {
    if (it().step != falls || !stands()) return;
    it().set_speed(0, 0);
    it().flags.repeats = false;
    around_.play(203);
    if (it().variant == throws_and_flees) return throw_or_walk();
    choose_what_follows();
}

// He counts as beaten from now on
void Soldier::begin_to_flee() {
    start(&Soldier::flee, goes);
    it().sprite.begin_again();
    it().speed.y = 0;
    it().sprite.speed = 32;
    look_at_player();
    it().flags.looks_left = !it().flags.looks_left;
    go(by_level(0x1d0, 0x200, 0x200, 0x200));
    it().flags.repeats = true;
    it().more().is_made = it().more().own_29 = true;
    leave_something();
    it().health = 0;
    count_beaten(it(), place(), around_);
}

void Soldier::flee() {
    if (stands()) it().speed.y = 0;
    if (it().contact.wall_ahead) turn_round();
}

void Soldier::begin_to_shoot() {
    constexpr std::uint32_t shoots_less = 0x4000;
    start(&Soldier::shoot, takes_aim);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(20, 16, 12, 8));
    it().count = has(shoots_less) ? 2 : 3;
}

void Soldier::shoot() {
    constexpr int fires_now = 64;  // of the animation
    if (it().step == takes_aim) {
        if (!ended() || --it().timer != 0) return;
        it().step = fires;
        it().flags.repeats = true;
        return;
    }
    if (it().age == fires_now) around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {30, 4}, .speed = {0x240, 0}, .acceleration = {}, .strike = 128}));
    if (ended() && --it().count == 0 && it().variant != throws_and_flees) begin_to_wait();
}

void Soldier::begin_to_throw() {
    start(&Soldier::throw_grenade, takes_grenade);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(12, 10, 8, 8));
    it().count = static_cast<std::int16_t>(by_level(28, 24, 20, 12));
}

void Soldier::throw_grenade() {
    constexpr int throws_now = 128;  // of the animation
    if (it().step == takes_grenade) {
        if (ended() && --it().timer == 0) it().step = throws;
    } else if (it().step == throws) {
        if (it().age == throws_now) around_.make(std::make_unique<Grenade>(around_, it(), Body::Pair{30, 4}));
        if (!ended() || --it().count >= 0) return;
        it().count = 0;
        it().step = has_thrown;
    } else if (++it().count > 3) {
        if (it().variant == throws_and_flees) return begin_to_flee();
        begin_to_wait();
    }
}

void Soldier::begin_to_rush() {
    start(&Soldier::rush, lowers_head);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(20, 16, 12, 8));
    it().count = 16;
    strike(124);
}

void Soldier::rush() {
    constexpr int slows_down = 112;  // of the animation
    if (it().step == lowers_head) {
        if (!ended() || --it().timer != 0) return;
        it().step = rushes;
        it().age = 0;
        around_.play(306);
    } else if (it().step == rushes) {
        if (it().age < slows_down)
            go(0x260);
        else
            slow_down(64);
        if (!ended() || --it().count != 0) return;
        it().speed.x = 0;
        it().step = stops;
    } else if (ended()) {
        if (it().variant == goes_about || it().variant == comes_near) return begin_to_walk(-1);
        begin_to_wait();
    }
}

}  // namespace game
