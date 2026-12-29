#include "Game/Enemies/PilafsMachines/GreatRobot.hpp"

#include "Game/Enemies/PilafsMachines/GreatRobotArms.hpp"
#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace game {
namespace {

constexpr engine::AnimationName smoke{69, 2};  // animations
constexpr int hovers = 208;  // sounds
constexpr int explodes = 504;
constexpr int bursts_apart = 505;
constexpr int near = 0x5000;

}  // namespace

bool GreatRobot::enter() {
    set_up();
    look_at_player();
    it().set_box({-28, -102, 28, 68});
    it().set_picture_box(ThingState::body_box, {-30, -40, 30, 30});
    it().first_hit_step = 0;
    PlacedFlags& more = it().more();
    more.keeps_being_hit = more.is_heavy = more.is_machine = more.ends_in_own_way = more.stands_firm = more.is_solid = true;
    it().flags.stays_when_far = it().flags.hidden = true;
    it().sprite.palette = 1;
    if (const ThingState* const arms = around_.make(std::make_unique<GreatRobotArms>(around_, *this, it())); arms != nullptr) it().target = around_.name_of(*arms);
    begin_to_wait();
    return true;
}

void GreatRobot::begin_to_wait() {
    if (it().health <= 0) return begin_breaking();
    stand_ready();
    it().more().stands_firm = true;
    start(&GreatRobot::wait, fights);
    look_at_player();
    it().flags.repeats = true;
    it().set_speed(0, 0);
    it().timer = in_16_bits(by_level(80, 40, 32, 32));
    it().path_time = static_cast<std::uint8_t>(by_level(64, 32, 20, 20));
}

void GreatRobot::forget_ended_moves() {
    const ThingState* const arms = around_.find(it().target);
    if (arms == nullptr) return;
    for (int arm = 0; arm < 2; ++arm)
        if (!GreatRobotArms::is_busy(*arms, arm)) arm_moves_[static_cast<std::size_t>(arm)] = ArmMove::none;
    if (!GreatRobotArms::is_busy(*arms, GreatRobotArms::hatch)) hatch_move_ = HatchMove::none;
}

GreatRobot::ArmMove GreatRobot::choose_arm_move() {
    switch (pick(chance(16), {2, 5, 3, 6})) {
        case 1: return ArmMove::throws;
        case 2: return ArmMove::sends_rocket;
        case 3: return ArmMove::shoots;
        default: return ArmMove::none;
    }
}

void GreatRobot::choose_moves() {
    if (arm_moves_[0] == ArmMove::none && arm_moves_[1] == ArmMove::none) {
        if (--it().timer < 0) {
            arm_moves_.fill(choose_arm_move());
            if (arm_moves_[0] == ArmMove::shoots) {
                const bool does_it_right = around_.level().mode.is_easier || chance(4) != 0 || it().level != 0;
                aims_low_ = around_.level().mode.is_easier || (distance_x() < near) == does_it_right;
            }
            it().timer = in_16_bits(by_level(80, 40, 32, 32));
        }
    } else if (arm_moves_[0] == ArmMove::shoots && it().level != 0) {
        aims_low_ = distance_x() < near;
    }
    if (hatch_move_ == HatchMove::none && --it().path_time == 0) {
        hatch_move_ = chance(2) != 0 ? HatchMove::sends_rocket : HatchMove::sends_missile;
        it().path_time = static_cast<std::uint8_t>(by_level(64, 32, 20, 20));
    }
}

void GreatRobot::wait() {
    do_not_sink();
    forget_ended_moves();
    if (around_.shows_nothing()) return;
    choose_moves();
    hover();
}

void GreatRobot::stir_ground_below(bool goes_ahead) {
    constexpr int ground = 68;
    const std::array<int, 2> places = goes_ahead ? std::array{40, -10} : std::array{8, -40};
    if (it().count % 8 == 0) {
        for (const int x : places) puff(around_, it(), {x, ground}, Puff::moving(smoke, {0, 112}, {0, -17}, around_));
        around_.shake(2);
    }
    if (it().count % 16 != 0) return;
    around_.play(hovers);
    for (const int x : places) debris(around_, it(), {x, ground}, Debris::Kind::any_of_two, Debris::Start::flies_up);
    ThingState::Flags& flags = it().flags;
    const bool looked_left = flags.looks_left;
    if (!goes_ahead) flags.looks_left = !looked_left;
    dust(around_, it(), {-36, ground});
    flags.looks_left = looked_left;
}

// `count` says how long it still goes, below 0 back
void GreatRobot::hover() {
    if (it().count == 0) {
        slow_down(8);
        return choose_way();
    }
    const bool goes_ahead = it().count > 0;
    stir_ground_below(goes_ahead);
    go_faster(goes_ahead ? 4 : -4, 96);
    it().count = in_16_bits(it().count + (goes_ahead ? -1 : 1));
}

void GreatRobot::choose_way() {
    constexpr int too_far = 24;
    constexpr int steps = 32;
    if (++it().path_step % 32 != 0 || chance(4) != 0) return;
    const int away = place().x - (it().place.x >> 8);
    const bool goes_back = std::abs(away) > too_far ? away > 0 : chance(2) != 0;
    it().count = goes_back ? -steps : steps;
}

void GreatRobot::begin_breaking() {
    start(&GreatRobot::break_apart, breaks);
    it().set_speed(0, 0);
    it().flags.no_hits = true;
}

void GreatRobot::break_apart() {
    forget_ended_moves();
    constexpr int light_until = 16;
    if (it().count > light_until) return lie_there();
    if (it().step == bursts) return burst_in_light();
    if (it().step == breaks && ended()) {
        it().step = still_breaks;
        it().flags.repeats = true;
    }
    if (it().timer % 4 == 0) {
        const auto beside = [this](int place) { return place + 0x1fff - chance(0x4000); };
        const int x = beside(it().place.x);
        flash_at(around_, &it(), {x, beside(it().place.y)}, {72, 1});
        around_.play(explodes);
        if (it().timer % 8 == 0) {
            throw_pieces(1);
            it().shake_time = 8;
        }
    }
    if (it().timer == 48) {
        it().timer = 4;  // from now on this is how large the light is
        around_.shake(7);
        around_.flash();
        flash(around_, &it(), {72, 2});
        around_.play(bursts_apart);
        throw_pieces(3);
        it().step = bursts;
    }
    ++it().timer;
}

void GreatRobot::burst_in_light() {
    constexpr int largest = 64;
    constexpr int but_the_first = 0x3e;
    engine::Display& display = around_.tools().display;
    const Body::Pair corner = around_.corner();
    display.shade_and_mix_sprites(engine::Display::Shade::white, but_the_first, 13, engine::Display::everything, {});
    display.show_circle({.x = (it().place.x >> 8) - corner.x + it().shake_x, .y = (it().place.y >> 8) - corner.y + it().shake_y, .radius = it().timer}, {.effects = true}, {.effects = false});
    it().timer = in_16_bits(std::min(it().timer + 4, largest));
    if (it().count == 8) around_.tools().fades.start(0, engine::ColourFades::Way::to_white).speed = 0x300;
    if (it().count == 16) {
        display.hide_circle();
        display.clear_mix();
    }
    ++it().count;
}

void GreatRobot::lie_there() {
    if (it().count == 72) {
        around_.tools().fades.start(0, engine::ColourFades::Way::from_white).speed = -128;
        it().step = is_broken;
        it().more().is_solid = false;
    }
    if (it().count == 180) count_beaten(it(), place(), around_);
    ++it().count;
}

}  // namespace game
