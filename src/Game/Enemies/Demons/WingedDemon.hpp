#pragma once
// The demon with the wings, always in the air: strikes, dives from above the player, flies across the whole screen, and shoots a ray out of his mouth.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class WingedDemon final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int {
        floats = 0, flies = 1, gets_ready = 2, aims = 3, shoots = 4, rests = 5, flies_across_screen = 6, stops = 7, vanishes = 8, comes_back = 9, waits_above = 10, dives = 11,
        has_dived = 12, strikes = 13, ends_strike = 14, guards = 15, is_beaten = 16, falls_down = 17, recovers = 25
    };

    void recover() override;
    void guard() override;
    Guarding guarding() const override { return {.step = guards, .steps = 12}; }
    void strike_back() override { choose_attack(); }
    void go_on_after_guard() override { choose(); }
    void choose();
    void choose_attack();
    void start_in_the_air(void (WingedDemon::*what)(), Step step, int fastest_fall = 0);
    void end_attack();
    struct Steering {
        int near, far;  // where the player should be
        int back, fastest_back;
        int slower;
        int ahead, fastest_ahead;
    };
    void steer(const Steering& how);

    void come_in();
    void get_up();
    void begin_to_wait();
    void wait();
    void begin_to_approach();
    void approach();
    void begin_to_fly_back();
    void begin_to_fly_ahead();
    void go_on_flying();
    void begin_to_strike();
    void strike_with_claws();
    void begin_to_vanish();
    void vanish_and_dive();
    void begin_to_fly_across();
    void fly_across();
    void wait_beside_screen();
    void begin_to_shoot();
    void shoot();
    void begin_to_end();
    void end();
};

}  // namespace game
