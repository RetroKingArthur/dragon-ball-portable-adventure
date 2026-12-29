// The missile without its hull: it charges at the player and shoots with its ray.
#include "Game/Enemies/RedRibbon/GiantMissile.hpp"

#include "Game/Enemies/RedRibbon/GiantRay.hpp"

namespace game {
namespace {

constexpr int flies_off = 400;  // sounds

}  // namespace

void GiantMissile::begin_to_return() {
    if (it().health <= 0) return begin_breaking();
    take_up(&GiantMissile::return_to_place, hovers_open);
    it().set_acceleration(0, 0);
    it().path_time = static_cast<std::uint8_t>(by_level(64, 32, 18, 16));
    // So far beside its usual place
    it().timer = in_16_bits(31 - chance(64));
    it().count = in_16_bits(31 - chance(64));
}

void GiantMissile::return_to_place() {
    go_to_column(178 - it().timer, 182 + it().timer, {72, 0x300, 64});
    go_to_height(78 - it().count, 82 + it().count, {72, 0x200, 64});
    if (--it().path_time == 0 || (it().speed.x == 0 && it().speed.y == 0)) choose_attack();
}

void GiantMissile::begin_to_charge() {
    take_up(&GiantMissile::charge, hovers_open);
    it().more().stands_firm = true;
    it().timer = 8;
    show_anger();
    strike(93);
}

void GiantMissile::aim_charge() {
    constexpr Pace pace{56, 0x340, 104};
    constexpr int near_enough = 0x1000;
    const bool goes_across = go_to_column_of(0x3600, near_enough, pace);
    const bool goes_down = go_to_height_of(near_enough, pace);
    if (it().step != aims) return;
    if (!goes_across && !goes_down) ++it().path_time;
    if (it().path_time <= 12) return;
    it().path_step = 0;
    it().step = waits_for_charge;
    it().flags.repeats = false;
    it().set_speed(0, 0);
}

void GiantMissile::charge() {
    switch (it().step) {
        case hovers_open:
            if (++it().path_step > 12) {
                it().flags.repeats = it().flags.ended = false;
                it().step = turns_to_charge;
            }
            return aim_charge();
        case turns_to_charge:
            if (ended()) {
                it().step = aims;
                it().flags.repeats = true;
            }
            return aim_charge();
        case aims: return aim_charge();
        case waits_for_charge:
            if (++it().path_step <= by_level(16, 14, 10, 10)) return;
            it().step = charges;
            it().flags.repeats = true;
            it().speed.x = in_16_bits(by_level(0x500, 0x600, 0x680, 0x680));
            it().path_time = 0;
            around_.play(flies_off);
            return;
        case charges: return fly_across();
        case ends_charge:
            if (!ended()) return;
            it().more().stands_firm = false;
            end_fury_if_due();
            return go_on_after_attack();
        default: return;
    }
}

void GiantMissile::fly_across() {
    ++it().path_time;
    if (it().path_time % 8 == 0) it().flags.has_struck = false;  // it can strike him again
    if (it().path_time > 32) slow_down(48);
    if (it().path_time > 40) stop_striking();
    go_to_height_of(0x800, {24, 0x120, 48});
    if (it().speed.x >= 0x200) return;
    it().more().stands_firm = false;
    end_fury_if_due();
    it().speed.x = 0x200;
    it().step = ends_charge;
    it().flags.repeats = false;
}

void GiantMissile::begin_ray() {
    take_up(&GiantMissile::use_ray, turns_to_shoot);
    it().more().stands_firm = true;
    it().timer = 8;
    it().count = 0x100;
    it().path_step = static_cast<std::uint8_t>(by_level(12, 10, 8, 6));
    show_anger();
}

void GiantMissile::look_for_place() {
    if (it().path_step != 0) {
        --it().path_step;
        return;
    }
    constexpr int before_him = -0x6000;
    constexpr Pace across{88, 0x400, 104};
    const bool goes_across = [&] {
        if (it().sprite.x <= 256) return go_to_column_of(before_him, 0x400, across);
        go_faster(-across.faster, across.fastest);
        return true;
    }();
    const bool goes_down = go_to_height_of(0x800, {18, 0x1b0, 40});
    if (!goes_across && !goes_down) ++it().path_time;
    if (it().path_time <= 12 && --it().count >= 0) return;
    it().path_step = 0;
    it().step = gathers;
    it().set_speed(0x1a0, 0);
    it().shake_time = 8;
}

void GiantMissile::gather() {
    if (++it().path_step <= by_level(36, 24, 18, 18)) return;
    it().step = begins_ray;
    it().flags.repeats = false;
    it().speed.x = 0x260;
    it().path_time = it().path_step = 0;
    // How it moves while it shoots: 1 and 2 up, 3 and 4 down
    if (it().level != 0) it().path_step = static_cast<std::uint8_t>((it().sprite.y < 80 ? 3 : 1) + chance(2));
    around_.make(std::make_unique<GiantRay>(around_, it()));
}

void GiantMissile::send_ray() {
    ++it().path_time;
    if (it().path_time > 15) {
        switch (it().path_step) {
            case 1: go_faster_down(-18, 0x1b0); break;
            case 2: go_faster_down(-36, 0x200); break;
            case 3: go_faster_down(18, 0x1b0); break;
            case 4: go_faster_down(36, 0x200); break;
            default: break;
        }
    }
    if (it().path_time <= 56) return;
    it().more().stands_firm = false;
    end_fury_if_due();
    it().step = ends_ray;
    it().flags.repeats = false;
}

void GiantMissile::use_ray() {
    switch (it().step) {
        case turns_to_shoot:
            if (ended()) {
                it().step = looks_for_place;
                it().flags.repeats = true;
            }
            return look_for_place();
        case looks_for_place: return look_for_place();
        case gathers: return gather();
        case begins_ray:
            if (ended()) {
                it().step = sends_ray;
                it().flags.repeats = true;
            }
            return send_ray();
        case sends_ray: return send_ray();
        case ends_ray:
            if (ended()) go_on_after_attack();
            return;
        default: return;
    }
}

}  // namespace game
