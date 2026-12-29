#include "Game/Enemies/RedRibbon/MetalMan.hpp"

#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Enemies/RedRibbon/MetalShell.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

bool MetalMan::enter() {
    if (!appear({.name = "metal-man", .tiles = 77, .box = {-20, -2, 20, 43}, .first_hit_step = 9})) return false;
    PlacedFlags& more = it().more();
    more.ends_in_own_way = more.is_machine = more.is_heavy = true;
    around_.make(std::make_unique<MetalShell>(around_, it(), MetalShell::Kind::whole));
    it().variant == stands ? begin_to_wait() : choose_what_follows();
    return true;
}

void MetalMan::recover() {
    if (it().health <= 0) return begin_to_break();
    if (it().variant != stands) return choose_what_follows();
    chance(4) != 0 ? begin_to_wait() : begin_to_fire();
}

void MetalMan::choose() {
    const int number = chance(16);
    look_at_player();
    if (it().sprite.x >= 33 && it().sprite.x <= 207 && distance_x() < 0x4800) {
        it().more().own_28 = true;
        return choose_near();
    }
    int charges_now = 0;
    if ((it().level != 0 || chance(2) != 0) && sees_player()) charges_now = it().level != 0 ? 6 : 4;
    switch (pick(number, {charges_now, 1, 1, 8, 5, 1})) {
        case 0: return begin_to_charge();
        case 1: return begin_to_fire();
        case 2: return begin_to_wait();
        case 3: return begin_to_walk(false);
        case 4: return begin_to_run();
        case 5: return begin_to_walk(true);
        default: return;
    }
}

void MetalMan::choose_near() {
    struct Shares {
        int charge, fire, wait, walk, run, back;
    };
    const int number = chance(16);
    const int distance = distance_x();
    Shares shares = distance < 0x1800 ? Shares{4, 1, 1, 1, 1, 8} : distance < 0x4800 ? Shares{5, 2, 5, 2, 0, 2} : distance < 0x8c00 ? Shares{1, 2, 3, 7, 2, 1} : Shares{0, 2, 1, 9, 4, 0};
    if (distance < 0x1800 && it().contact.wall_behind) shares = {6, 1, 2, 1, 6, 0};
    if ((it().level != 0 || chance(2) != 0) && sees_player()) shares.charge += it().level != 0 ? 3 : 2;
    switch (pick(number, {shares.charge, shares.fire, shares.wait, shares.walk, shares.run, shares.back})) {
        case 0: return begin_to_charge();
        case 1: return begin_to_fire();
        case 2: return begin_to_wait();
        case 3: return begin_to_walk(false);
        case 4: return begin_to_run();
        case 5: return begin_to_walk(true);
        default: return;
    }
}

void MetalMan::begin_to_wait() {
    if (it().health <= 0) return begin_to_break();
    start(&MetalMan::wait, waits);
    it().flags.repeats = true;
    it().set_speed(0, 0);
    const int time = by_level(56, 50, 46, 38);
    it().timer = static_cast<std::int16_t>(it().variant == stands ? time * 2 : time);
}

void MetalMan::wait() {
    if (--it().timer != 0) return;
    it().timer = static_cast<std::int16_t>(by_level(56, 50, 46, 38));
    it().variant == stands ? begin_to_fire() : choose_what_follows();
}

void MetalMan::begin_to_walk(bool back) {
    start(&MetalMan::walk, back ? walks_back : walks);
    it().sprite.begin_again();
    look_at_player();
    it().speed.y = 0;
    go(back ? -128 : by_level(128, 160, 192, 208));
    it().timer = 1;
}

void MetalMan::begin_to_run() {
    begin_to_walk(false);
    it().sprite.speed = 24;
    go(by_level(0x110, 0x120, 0x140, 0x160));
}

void MetalMan::walk() {
    if (!ended()) return;
    if (--it().timer <= 0) return it().variant == stands ? look_at_player() : choose_what_follows();
    if (it().timer == 1) it().flags.repeats = false;
}

void MetalMan::begin_to_charge() {
    start(&MetalMan::charge, takes_a_swing);
    look_at_player();
    it().set_speed(0, 0);
    it().timer = static_cast<std::int16_t>(by_level(40, 32, 20, 8));
    it().count = static_cast<std::int16_t>(by_level(48, 40, 24, 20));
    strike(51);
    std::int16_t& power = it().extra_power[ThingState::strike_box];
    if (around_.level().difficulty != 0) power = static_cast<std::int16_t>(power + 20);
    it().more().stands_firm = true;
}

// It moves only in single steps of the animation
void MetalMan::charge() {
    it().speed.x = 0;
    if (it().step == takes_a_swing) {
        if (it().age == 80) go(-0x600);
        if (!ended() || --it().timer != 0) return;
        it().step = charges;
        go(0x800);
    } else if (it().step == charges) {
        if (it().age == 48) go(0xc00);
        if (it().age == 112) strike_ground();
        if (!ended() || --it().count != 0) return;
        it().variant == stands ? look_at_player() : choose_what_follows();
    }
}

void MetalMan::strike_ground() {
    around_.play(609);
    around_.shake(3);
    dust(around_, it(), {24, 43});
    it().flags.looks_left = !it().flags.looks_left;
    dust(around_, it(), {-32, 43});
    it().flags.looks_left = !it().flags.looks_left;
    debris(around_, it(), {24, 43}, Debris::Kind::any_of_three, Debris::Start::flies_up);
    debris(around_, it(), {32, 43}, Debris::Kind::any_of_three, Debris::Start::flies_up);
    it().more().stands_firm = false;
}

void MetalMan::begin_to_fire() {
    start(&MetalMan::fire, aims);
    it().set_speed(0, 0);
    look_at_player();
    it().more().stands_firm = true;
}

void MetalMan::fire() {
    if (it().step == aims) {
        if (!ended()) return;
        it().step = fires;
        const bool finds = (place().flags & sometimes_finds_its_way) != 0 ? chance(2) != 0 : (place().flags & finds_its_way) != 0;
        if (finds)
            around_.make(std::make_unique<Missile>(around_, it(), Missile::Plan{.from = {8, 8}, .speed = 0x200, .acceleration = 4, .waits = 8, .turn = 80, .steps = 80, .strike = 53}));
        else
            around_.make(std::make_unique<Rocket>(around_, it(), Rocket::Plan{.from = {8, 8}, .speed = {0x240, 0}, .acceleration = {16, 0}, .strike = 53}));
    } else if (it().step == fires) {
        if (it().age == 0x100) it().more().stands_firm = false;
        if (ended()) it().variant == stands ? begin_to_wait() : choose_what_follows();
    }
}

void MetalMan::begin_to_break() {
    if (it().saved_palette != 0) it().sprite.palette = it().saved_palette;
    stop_flicker(around_, it());
    start(&MetalMan::break_up, breaks);
    it().set_speed(0, 0);
    it().flags.no_hits = true;
}

void MetalMan::break_up() {
    if (it().timer % 4 == 0) {
        flash_somewhere();
        if (it().timer % 8 == 0) {
            debris(around_, it(), {}, Debris::Kind::any_of_two, Debris::Start::flies_up);
            it().shake_time = 8;
        }
    }
    if (it().timer == 48) {
        around_.shake(7);
        around_.flash();
        flash(around_, &it(), {72, 2});
        around_.play(505);
        it().flags.gone = true;
    }
    ++it().timer;
}

}  // namespace game
