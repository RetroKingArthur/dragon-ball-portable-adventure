#pragma once
// Rushes forth and back with his head first, strikes up and jumps after it.
#include "Game/Enemies/Fighters/TurtleStudent.hpp"

namespace game {

class Krillin final : public TurtleStudent {
public:
    using TurtleStudent::TurtleStudent;
    bool enter() override;

private:
    enum Step : int {
        walks = 2, strikes_up = 19, strikes_wide = 25, kicks_in_air = 26, begins_rush = 31, rushes = 32, ends_rush = 33, turns_round = 34, guards = 74
    };
    enum Jump : int { after_him, after_strike, only_falls };

    const char* colours_of_fury() const override { return is_strong() ? "krillin-2" : "krillin-1"; }
    Guarding guarding() const override { return {.step = guards, .steps = 12, .too_often = 4, .moves = false}; }
    void strike_back() override { stands() ? begin_to_kick() : begin_to_rush(); }
    void go_on_after_guard() override { choose(); }
    void choose() override;
    void choose_near();
    bool is_quick() { return it().level != 0 || is_strong(); }

    void come_in();
    void go_off();
    bool attacks_on_his_way() override;
    void wait_nearby() override;
    void begin_to_run();
    void run();
    void begin_to_hop();
    void begin_to_hop_back();
    void leave_ground() override;
    bool act_in_air() override;
    int jump_when_he_falls() const override { return only_falls; }
    void begin_to_kick();
    void kick();
    void begin_combination();
    void strike_on();
    void begin_to_strike_up();
    void strike_up();
    void begin_to_rush();
    void rush();
    void turn_for_next_rush();
    void begin_wave();
};

}  // namespace game
