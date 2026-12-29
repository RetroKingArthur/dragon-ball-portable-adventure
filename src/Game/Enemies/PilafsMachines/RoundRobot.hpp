#pragma once
// Shu's machine: strikes with its fists, rolls and jumps, holds the player in its flames and throws bombs. It fights together with Mai's.
#include "Game/Enemies/PilafsMachines/WarMachine.hpp"

namespace game {

class RoundRobot final : public WarMachine {
public:
    using WarMachine::WarMachine;
    bool enter() override;

    enum Step : int {
        stands_there = 0, walks = 1, walks_back = 2, draws_back = 3, punches = 4, lifts_arm = 5, swings = 6, throws_low = 8, throws_high = 9, opens = 10, reaches_out = 11,
        holds = 12, burns = 13, reached_nobody = 14, closes = 15, crouches = 16, rises = 17, falls = 18, has_landed = 19, gets_up = 20, guards = 21, first_hit = 22, breaks = 24
    };

private:
    const char* colours_of_fury() const override { return place().colour == 0 ? "round-robot-1" : "round-robot-2"; }
    Guarding guarding() const override { return {.step = guards, .steps = 16}; }
    void strike_back() override;
    void recover() override { begin_to_wait(); }
    void choose();
    void choose_after_walk();
    bool has_wall_ahead() { return is_at_limit(71); }
    void begin_attack(void (RoundRobot::*what)(), Step step);
    void show_anger_and_hurry();
    void end_attack();

    void wait_for_fight() { wait_for_talk(); }
    void leave_level() { leave_after_talk("round-robot-leave"); }
    void begin_to_wait();
    void wait();
    void begin_to_walk(Step step, int steps);
    void walk();
    void begin_to_strike(Step step);
    void use_fists();
    void begin_to_throw();
    void throw_bomb();
    void begin_to_burn();
    void burn();
    void has_caught_him();
    void begin_to_jump(bool high);
    void jump();
    void leap();
    void land();
};

// The arms in front of it, which are a picture for themselves
class RoundRobotArms final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

class RoundRobotFlames final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

// The bomb in its hand
class BombInHand final : public Helper {
public:
    using Helper::Helper;
    // Where the hand is at this age of the animation, when it throws low. In pixels
    static Body::Pair place_at(int age);
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
