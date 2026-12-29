#pragma once
// Mai's machine on two legs: hops and dashes, jumps out of the picture and comes down on the player, throws flames and has rockets.
#include "Game/Enemies/PilafsMachines/WarMachine.hpp"

namespace game {

class WalkerRobot final : public WarMachine {
public:
    using WarMachine::WarMachine;
    bool enter() override;

    enum Step : int {
        stands_there = 0, moves = 1, opens = 2, sends_flames = 3, closes = 4, crouches = 6, is_up = 7, comes_down = 8, has_landed = 9, gets_up = 10, sends_rocket = 12, first_hit = 13,
        breaks = 15
    };

private:
    const char* colours_of_fury() const override { return place().colour == 0 ? "walker-robot-1" : "walker-robot-2"; }
    void recover() override { begin_to_wait(); }
    void guard() override;
    void choose();
    void begin_attack(void (WalkerRobot::*what)(), Step step);
    void end_shooting();

    void wait_for_fight() { wait_for_talk(); }
    void leave_level() { leave_after_talk("walker-robot-leave"); }
    void begin_to_wait();
    void wait();
    void begin_to_hop(int times);  // below 0: back
    void hop();
    void begin_to_dash(int speed);
    void dash();
    void begin_to_shoot(void (WalkerRobot::*what)());
    void begin_flames();
    void send_flames();
    void begin_rocket() { begin_to_shoot(&WalkerRobot::send_rocket); }
    void send_rocket();
    void begin_to_jump(bool short_one);
    void jump();
    void stay_above();
    void go_above_player();
    void come_down();
    void land();
    int time_above() { return by_level(128, 104, 96, 96); }
};

// On the ground, while it is above the picture
class WalkerRobotShadow final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
