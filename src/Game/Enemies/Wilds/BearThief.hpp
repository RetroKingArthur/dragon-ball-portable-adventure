#pragma once
// Thrusts with his sword, or strikes the ground with it, and a wave runs along.
#include "Game/Enemies/Boss.hpp"

namespace game {

class BearThief final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int { stands_there = 0, walks = 1, walks_back = 2, thrusts = 3, strikes = 7, guards = 11 };

    void recover() override { begin_to_wait(); }
    Guarding guarding() const override { return {.step = guards, .steps = 8, .stays_in_air = true}; }
    void strike_back() override { chance(4) != 0 ? begin_to_thrust() : begin_to_smash(); }
    void drop_weapon() override;
    void choose();
    void prepare(int until_strike, int after_it, int number);
    void end_attack();

    void come_in();
    void begin_to_wait();
    void wait();
    void begin_to_walk(int speed, Step step);
    void walk();
    void walk_back();
    void choose_at_end();
    void begin_to_thrust();
    void thrust();
    void begin_to_smash();
    void smash();
};

// Runs along the ground. The player can send it as well.
class SwordWave final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
