#include "Game/Enemies/Machines/Robot.hpp"

#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/Shots.hpp"

#include <cstdlib>

namespace game {
namespace {
constexpr int comes_to_ground = 203;  // a sound
}

bool Robot::enter() {
    set_up();
    use_looks("robot");
    look_at_player();
    it().set_box({-8, -12, 8, 10});
    it().first_hit_step = 16;
    constexpr engine::AnimationName bomb{114, 0};
    const bool has_room = has(is_bomb) ? give_picture(49, bomb, Colours::kept) : give_picture(49, {static_cast<std::uint16_t>(around_.data().figure("robot", place().colour)), 0});
    if (has(is_bomb)) flicker(around_, it(), around_.data().flicker("robot"), ColourFlicker::Kind::until_stopped);
    if (!has_room) return false;
    PlacedFlags& more = it().more();
    more.is_machine = true;
    if (has(safe_at_first)) it().safe_time = 120;
    if (has(stops_shots)) more.stops_shots = true;
    if (has(is_bomb)) {
        more.ends_in_own_way = true;
        constexpr int burns = 180;
        if (!has(never_explodes)) it().charge = static_cast<std::int8_t>(burns);
    }
    if (it().variant <= flies_about) {
        constexpr int usual_way = 128;
        it().own_time = static_cast<std::int16_t>(place().area.x != 0 || place().area.width != 0 ? 0 : it().ahead(usual_way));
    }
    if (has(begins_below) && it().variant != jumps_in) {
        begin_to_come_up();
    } else if (it().variant == comes_near) {
        choose_near();
    } else if (it().variant == jumps_in) {
        it().health = 1;
        it().flags.may_fall_out = true;
        more.cannot_turn = true;
        begin_to_jump_in();
    } else {
        choose_what_follows();
    }
    return true;
}

// Only in every other step
void Robot::burn_down() {
    if (it().charge != 0 && (around_.level().steps & 1) != 0) --it().charge;
}

void Robot::choose_what_follows() {
    if (it().variant == comes_near) return it().more().own_28 ? choose_near() : choose_coming();
    if (it().variant == stays || it().variant == watches) return choose_standing();
    choose();
}

void Robot::choose() {
    struct Shares {
        int wait, attack, go;
    };
    const bool flies = it().variant == flies_about;
    const int number = chance(16);
    if (is_burnt_down()) return begin_to_break();
    Shares shares = flies ? Shares{4, 1, 11} : Shares{5, 2, 9};
    if (sees_player()) shares = it().level != 0 ? Shares{3, 9, 4} : Shares{6, 6, 4};
    if (has_fuse()) shares = {1, 0, shares.go + shares.attack + shares.wait};
    switch (pick(number, {shares.wait, shares.attack, shares.go})) {
        case 0: return begin_to_wait();
        case 1: return attack();
        case 2:
            turns_at_ends(it().own_time);
            return flies ? begin_to_fly(1) : begin_to_hop(false);
        default: return;
    }
}

void Robot::choose_coming() {
    constexpr int longest = 16;
    const int number = chance(16);
    look_at_player();
    if (is_burnt_down()) return begin_to_break();
    if (it().sprite.x >= 33 && it().sprite.x <= 207) {
        chance(1);  // the original draws a number for nothing
        const int near = 0x77ff - chance(0x1000);
        if (distance_x() < near || ++it().own_time > longest) {
            has_come();
            return choose_near();
        }
    }
    int attacks = 1;
    int hops = 7;
    if ((it().level != 0 || chance(2) != 0) && sees_player()) attacks = it().level != 0 ? 4 : 2;
    if (has_fuse()) {
        hops += attacks;
        attacks = 0;
    }
    switch (pick(number, {1, attacks, hops, 7})) {
        case 0: return begin_to_wait();
        case 1: return attack();
        case 2: return begin_to_hop(false);
        case 3: return begin_to_fly(2);
        default: return;
    }
}

void Robot::choose_near() {
    struct Shares {
        int wait, attack, hop, fly, hop_back, fly_back, fly_far;
    };
    const int number = chance(16);
    const int distance = distance_x();
    if (is_burnt_down()) return begin_to_break();
    look_at_player();
    Shares shares = distance < 0x5800 ? Shares{1, 1, 1, 0, 5, 6, 2} : distance < 0x7000 ? Shares{8, 2, 2, 1, 2, 1, 4} : Shares{1, 1, 5, 6, 1, 0, 2};
    if ((it().level != 0 || chance(2) != 0) && sees_player()) shares.attack += it().level != 0 ? 3 : 1;
    if (has_fuse()) shares = distance < 0x1800 ? Shares{16, 0, 0, 0, 0, 0, 0} : distance < 0x7000 ? Shares{1, 0, 7, 7, 0, 0, 1} : Shares{1, 0, 6, 5, 0, 0, 4};
    if (is_beside_screen()) shares = {0, shares.attack, shares.hop, shares.fly + shares.fly_back, 0, 0, shares.hop_back + shares.wait};
    switch (pick(number, {shares.wait, shares.attack, shares.hop, shares.fly, shares.hop_back, shares.fly_back, shares.fly_far})) {
        case 0: return begin_to_wait();
        case 1: return attack();
        case 2: return begin_to_hop(false);
        case 3: return begin_to_fly(1);
        case 4: return begin_to_hop(true);
        case 5: return begin_to_fly(-1);
        case 6: return begin_to_fly(3);
        default: return;
    }
}

void Robot::choose_standing() {
    const int number = chance(16);
    if (is_burnt_down()) return begin_to_break();
    if (it().variant == watches) look_at_player();
    const int waits_on = !sees_player() ? 13 : it().level != 0 ? 6 : 8;
    if (number < waits_on) return begin_to_wait();
    attack();
}

void Robot::attack() {
    const int number = chance(16);
    if (has_fuse()) return it().variant != jumps_in ? begin_to_wait() : begin_to_sink();
    const int straight = has(also_finds_its_way) ? 4 : has(only_finds_its_way) ? 0 : 8;
    if (number < 8) return begin_to_shoot();
    begin_to_fire(number >= 8 + straight);
}

void Robot::go_on_after_attack() {
    if (it().level != 0) return choose_what_follows();
    begin_to_wait();
}

void Robot::begin_to_wait() {
    if (it().health <= 0) return begin_to_break();
    weigh_as_usual();
    start(&Robot::wait, waits);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(46, 23, 23, 23));
    it().flags.goes_through = false;
}

void Robot::wait() {
    burn_down();
    if (!stands()) return begin_to_fall();
    if (--it().timer != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(46, 23, 23, 23));
    choose_what_follows();
}

void Robot::begin_to_hop(bool back) {
    weigh_as_usual();
    start(&Robot::hop, gets_ready);
    it().set_speed(0, 0);
    it().path_time = back ? 1 : 0;
}

void Robot::begin_to_fall() {
    weigh_as_usual();
    start(&Robot::hop, comes_down);
    it().set_speed(0, 0);
}

void Robot::jump_off(bool back, int faster) {
    it().step = rises;
    it().flags.falls = it().flags.repeats = true;
    const int speed = by_level(0x140, 0x180, 0x200, 0x230) + faster;
    go(back ? -speed : speed);
    it().speed.y = static_cast<std::int16_t>(by_level(-0x240, -0x200, -0x180, -0x140));
}

void Robot::hop() {
    burn_down();
    if (it().contact.wall_ahead) turn_round();
    if (it().step == gets_ready) {
        if (ended()) jump_off(it().path_time != 0, still_comes() ? 128 : 0);
        return;
    }
    if (it().step == has_landed) {
        if (ended()) choose_what_follows();
        return;
    }
    if (it().step < rises || it().step > comes_down) return;
    if (it().step == rises && it().speed.y > -64) {
        it().step = turns_over;
        it().flags.repeats = it().flags.ended = false;
    }
    if (it().step == turns_over && ended()) {
        it().step = comes_down;
        it().flags.repeats = true;
    }
    if (!stands()) return;
    around_.play(comes_to_ground);
    it().set_speed(0, 0);
    it().step = has_landed;
    it().flags.repeats = false;
}

void Robot::begin_to_fly(int far) {
    set_weight(10, 128);
    start(&Robot::fly, flies);
    it().flags.repeats = it().flags.falls = true;
    const int speed = by_level(0x100, 0x170, 0x1d0, 0x200) + (still_comes() ? 128 : 0) + (far > 1 ? 0x100 : 0);
    go(far < 0 ? -speed : speed);
    it().timer = static_cast<std::int16_t>(std::abs(far) * 32);
    it().flags.goes_through = false;
    it().speed.y = static_cast<std::int16_t>(-128 - it().timer);
    around_.play(202);
}

void Robot::fly() {
    burn_down();
    if (it().step == has_landed) {
        if (ended()) choose_what_follows();
        return;
    }
    if (--it().timer == 0) return begin_to_fall();
    if (!stands()) return;
    around_.play(comes_to_ground);
    it().set_speed(0, 0);
    it().step = has_landed;
    weigh_as_usual();
}

void Robot::begin_to_shoot() {
    start(&Robot::shoot, lifts_arm);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(it().variant == jumps_in ? 1 : by_level(24, 20, 12, 6));
    it().count = static_cast<std::int16_t>(it().variant == jumps_in ? 1 : by_level(20, 16, 12, 8));
    it().path_step = 2;  // so many shots follow the first one
}

bool Robot::is_back_in_hole() {
    if (it().variant != jumps_in || place().y * parts_of_pixel > it().place.y) return false;
    it().place.y = place().y * parts_of_pixel;
    return true;
}

void Robot::shoot() {
    constexpr int fires_now = 2;  // of the animation
    burn_down();
    if (is_back_in_hole()) return begin_to_sink();
    if (it().step == lifts_arm) {
        if (!ended() || --it().timer != 0) return;
        it().step = shoots;
        it().flags.repeats = true;
    } else if (it().step == shoots) {
        if (it().age >> 4 == fires_now) {
            const auto speed = static_cast<std::int16_t>(by_level(0x280, 0x400, 0x480, 0x580));
            around_.make(std::make_unique<Bullet>(around_, it(), Bullet::Plan{.from = {16, -8}, .speed = {speed, 0}, .acceleration = {}, .strike = 77}));
        }
        if (!ended()) return;
        if (it().path_step == 0)
            it().step = lowers_arm;
        else if (--it().path_step == 0)
            it().flags.repeats = false;
    } else if (it().step == lowers_arm) {
        if (it().variant == jumps_in) return begin_to_sink();
        if (ended() && --it().count == 0) go_on_after_attack();
    }
}

void Robot::begin_to_fire(bool finds_its_way) {
    start(&Robot::fire, opens);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(24, 20, 12, 6));
    it().count = static_cast<std::int16_t>(by_level(20, 16, 12, 8));
    it().path_time = finds_its_way ? 1 : 0;
    if (it().variant != jumps_in) return;
    it().sprite.speed = 24;
    it().count = it().timer = 1;
}

void Robot::fire() {
    constexpr int fires_now = 3;  // of the animation
    burn_down();
    if (is_back_in_hole()) return begin_to_sink();
    if (it().step == opens) {
        if (!ended() || --it().timer != 0) return;
        it().step = fires;
        it().sprite.speed = 16;
    } else if (it().step == fires) {
        if (it().age >> 4 == fires_now) {
            constexpr Body::Pair from{20, -8};
            if (it().path_time != 0) {
                around_.make(std::make_unique<Missile>(around_, it(), Missile::Plan{.from = from, .speed = by_level(0x200, 0x220, 0x240, 0x260), .acceleration = 0, .waits = 8, .turn = 32, .steps = 128, .strike = 79}));
            } else {
                const auto speed = static_cast<std::int16_t>(by_level(0x220, 0x240, 0x280, 0x2b0));
                around_.make(std::make_unique<Rocket>(around_, it(), Rocket::Plan{.from = from, .speed = {speed, 0}, .acceleration = {16, 0}, .strike = 78}));
            }
        }
        if (!ended()) return;
        if (it().variant == jumps_in) return begin_to_sink();
        if (--it().count == 0) it().step = closes;
    } else if (it().step == closes && ended()) {
        go_on_after_attack();
    }
}

void Robot::begin_to_break() {
    weigh_as_usual();
    start(&Robot::break_up, waits);
    it().flags.repeats = true;
    it().speed = it().push;
    it().health = 0;
    if (!stands()) it().flags.is_still = false;
    it().timer = 60;
    it().flags.goes_through = false;
    it().flags.no_hits = true;
}

void Robot::break_up() {
    slow_down(16);
    if (stands()) it().speed.y = 0;
    if (it().timer % 8 == 0) {
        const int x = 31 - chance(64);
        puff(around_, it(), {x, 16 - chance(32)}, Puff::moving({69, 2}, {0, 112}, {0, -17}, around_));
        it().shake_time = 8;
        around_.play(600);
    }
    if (--it().timer >= 0) return;
    around_.make(std::make_unique<Explosion>(around_, it(), 86));
    it().vanish();
}

void Robot::begin_to_come_up() {
    constexpr int below = 176;
    start(&Robot::come_up, comes_from_below);
    it().flags.repeats = it().flags.goes_through = it().flags.stays_when_far = it().flags.no_hits = true;
    it().set_speed(0, -0x480);
    it().contact = {};
    around_.play(201);
    it().place.y += (below - ((it().place.y >> 8) - around_.camera().y)) * parts_of_pixel;
}

void Robot::come_up() {
    ThingState::Flags& flags = it().flags;
    if (it().path_step > 32)
        flags.stays_when_far = false;
    else
        ++it().path_step;
    if (it().step == comes_from_below) {
        // Through the floors, and into the next free place
        if (it().contact.any()) it().timer = 1;
        if (it().timer != 0 && it().path_step > 4) {
            if (it().contact.any() || ++it().count <= 3) return;
            flags.repeats = flags.goes_through = flags.no_hits = false;
            it().step = turns_over;
        } else if (opponent().place.y + 0x800 > it().place.y || (opponent().place.y > it().place.y && it().level != 0)) {
            flags.goes_through = flags.no_hits = flags.stays_when_far = false;
            begin_to_hop(false);
            jump_off(false, 0);
        }
    } else if (it().step == turns_over && ended()) {
        flags.no_hits = flags.stays_when_far = false;
        begin_to_fall();
    }
}

void Robot::begin_to_jump_in() {
    start(&Robot::jump_in, comes_from_below);
    it().flags.repeats = it().flags.goes_through = true;
    it().set_speed(0, -0x400);
    it().contact = {};
    it().flags.falls = it().flags.hidden = false;
    around_.play(200);
}

void Robot::begin_to_sink() {
    start(&Robot::jump_in, turns_over);
    it().flags.repeats = it().flags.falls = it().flags.goes_through = true;
    it().speed.x = 0;
    it().contact = {};
    it().flags.hidden = false;
}

void Robot::jump_in() {
    if (it().step == comes_from_below) {
        if (has_fuse()) {
            if (opponent().place.y - 0x1000 <= it().place.y) return;
            attack();
            it().step = turns_over;
            it().flags.repeats = false;
        } else if (opponent().place.y + 0x3000 > it().place.y) {
            attack();
            it().flags.falls = true;
            it().speed.y = -0x400;
        }
    } else if (it().step == turns_over) {
        if (!ended()) return;
        it().step = comes_down;
        it().flags.repeats = true;
    } else if (it().step == comes_down) {
        const int hole = place().y * parts_of_pixel;
        if (hole > it().place.y) return;
        if (has(jumps_once)) return it().vanish();
        it().place.y = hole;
        it().flags.falls = false;
        it().flags.hidden = true;
        const int own_time = place().extra[2] | place().extra[3] << 8;
        constexpr int usual_time = 256;
        if (++it().timer <= (own_time != 0 ? own_time : usual_time)) return;
        it().timer = 0;
        begin_to_jump_in();
    }
}

}  // namespace game
