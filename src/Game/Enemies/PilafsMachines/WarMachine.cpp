#include "Game/Enemies/PilafsMachines/WarMachine.hpp"

#include "Game/Things/Pictures/ColourFlicker.hpp"

namespace game {
namespace {
constexpr engine::AnimationName large_flash{72, 2};
constexpr engine::AnimationName smoke{69, 2};
constexpr int bursts = 505;
constexpr int hovers = 208;
}  // namespace

void WarMachine::show_anger() {
    if (!is_furious()) return;
    take_own_colours();
    show_fury(colours_of_fury());
}

void WarMachine::calm_down_again() {
    if (!is_furious()) return;
    take_own_colours();
    end_fury();
}

void WarMachine::wait_for_talk() {
    if (talk_is_over() || (it().timer == 0 && cue() > 3)) recover();
}

void WarMachine::leave_after_talk(const char* path) {
    if (talk_is_over() || (it().timer == 0 && cue() > 3 && follow(around_.data().path(path)))) it().vanish();
}

void WarMachine::begin_to_break(int first, Height pieces) {
    first_broken_step_ = first;
    pieces_ = pieces;
    take_own_colours();
    stop_flicker(around_, it());
    start(&WarMachine::break_down, first);
    it().set_speed(0, 0);
    it().flags.no_hits = true;
    if (!stands()) it().flags.is_still = false;
}

void WarMachine::throw_pieces(int count) {
    for (int i = 0; i < count; ++i) {
        const int x = 31 - chance(64);
        debris(around_, it(), {x, pieces_.lowest - chance(pieces_.range)}, Debris::Kind::any_of_two, Debris::Start::flies_up);
    }
}

void WarMachine::break_down() {
    if (stands()) {
        it().flags.is_still = true;
        it().speed.y = 0;
    }
    const int part = it().step - first_broken_step_;
    if (part == 2) return lie_broken();
    if (part == 0 && ended()) {
        ++it().step;
        it().flags.repeats = true;
    }
    if (it().timer % 4 == 0) {
        flash_somewhere();
        if (it().timer % 8 == 0) {
            throw_pieces(1);
            it().shake_time = 8;
        }
    }
    if (it().timer == 48) {
        around_.shake(7);
        around_.flash();
        flash(around_, &it(), large_flash);
        around_.play(bursts);
        throw_pieces(3);
        count_beaten(it(), place(), around_);
        it().more().unknown_14 = true;
        it().step = static_cast<std::uint8_t>(first_broken_step_ + 2);
    }
    ++it().timer;
}

void WarMachine::dust_on_both_sides(Puff::From from) {
    for (int i = 0; i < 2; ++i) {
        dust(around_, it(), from);
        it().flags.looks_left = !it().flags.looks_left;
    }
}

void WarMachine::stir_ground(int step, int feet) {
    if (step % 8 == 0) {
        for (const int x : {24, -4}) puff(around_, it(), {x, feet}, Puff::moving(smoke, {0, 112}, {0, -17}, around_));
        around_.shake(2);
    }
    if (step % 16 == 0) {
        debris(around_, it(), {24, feet}, Debris::Kind::any_of_two, Debris::Start::flies_up);
        dust(around_, it(), {-20, feet});
        around_.play(hovers);
    }
}

}  // namespace game
