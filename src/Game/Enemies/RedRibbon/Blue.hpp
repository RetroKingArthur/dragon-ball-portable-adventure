#pragma once
// The general with the strange powers: fights with fists and feet, dives from the air, makes the player stand still, and lets stones fall and fly.
#include "Game/Enemies/RedRibbon/BluePowers.hpp"
#include "Game/Enemies/Boss.hpp"

namespace game {

class Blue final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int {
        stands_there = 0, walks = 1, walks_back = 2, dashes = 3, slows_down = 4, hops_back = 5, lands_from_hop = 6, crouches = 7, jumps = 8, turns_over = 9, comes_down = 10,
        has_landed = 11, kicks = 12, punches = 13, gets_ready_to_dive = 14, dives = 15, ends_dive = 16, gathers = 17, blasts = 18, ends_blast = 19, begins_to_stare = 20, stares = 21,
        sends_wave = 22, holds_wave = 23, ends_wave = 24, looks_for_stones = 25, calls_stones = 26, lifts_arms = 27, holds_stones = 28, throws_stones = 29, goes_on_throwing = 30,
        ends_throwing = 31, lowers_arms = 32, guards = 33
    };

    void recover() override { begin_to_wait(); }
    Guarding guarding() const override { return {.step = guards, .steps = 12, .too_often = 2}; }
    void strike_back() override { choose_after_guard(); }
    void go_on_after_guard() override { choose(); }
    void choose();
    void choose_attack();
    void choose_after_guard();
    // Strikes and goes on with something else at once
    void maybe_strike_in_a_row();
    bool strikes_in_a_row() { return it().more().own_29; }
    void begin_attack(void (Blue::*what)(), Step step);
    void end_attack();
    bool strikes_who_is_near();
    void start_still(void (Blue::*what)(), Step step);
    void look_strange(int colours);

    void come_in();
    void begin_to_wait();
    void wait();
    void begin_to_walk(bool back);
    void walk();
    void begin_to_dash();
    void dash();
    void begin_to_hop_back();
    void hop_back();
    enum class Jump : std::uint8_t { away, to_dive };
    void begin_to_jump(Jump how);
    void begin_to_fall();
    void jump();
    void steer(int near, int far);
    void begin_to_dive();
    void dive();
    void begin_to_punch();
    void punch();
    void begin_to_kick();
    void kick();
    void begin_to_blast();
    void blast();
    void begin_to_stare();
    void stare();
    void begin_with_stones();
    void use_stones();
    void choose_stones();
    void see_how_high();
    void throw_now_and_then();
};

}  // namespace game
