#pragma once
// The desert bandit: strikes with fists and teeth, runs up to catch the player, sends waves. Puar floats beside him.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class Yamcha final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int {
        stands_there = 0, walks = 1, walks_back = 2, hops = 3, hops_back = 5, crouches = 7, jumps = 8, turns_over = 9, comes_down = 10, has_landed = 11, strikes = 12,
        gets_ready = 13, dashes = 14, runs = 15, catches = 16, throws = 17, follows_up = 18, gathers = 19, sends = 20, guards = 21, talks = 22
    };
    // The second time he is stronger
    bool is_again() const { return place().colour != 0; }

    void recover() override { begin_to_wait(); }
    Guarding guarding() const override { return {.step = guards, .steps = 12}; }
    void strike_back() override { distance_x() < 0x2800 ? begin_to_strike() : begin_to_dash(); }
    void choose();
    void begin_attack(void (Yamcha::*what)(), Step step);
    void leave_ground(void (Yamcha::*what)(), Step step);

    void come_in();
    void begin_to_wait();
    void wait();
    void begin_to_walk(int times);
    void walk();
    void begin_to_hop(int times_faster);
    void begin_to_hop_back();
    void turn_and_hop_back();
    void hop();
    void begin_to_jump_back();
    void begin_to_jump_to();
    void begin_to_fall();
    void jump();
    void land();
    void begin_to_strike();
    void strike_twice();
    void begin_to_dash();
    void dash();
    void begin_to_run();
    void run();
    void begin_to_catch();
    void hold_and_throw();
    void begin_to_follow_up();
    void follow_up();
    void begin_to_send();
    void send();
};

// The light in his hands. The player has it as well when he is Yamcha, and the wave.
class WaveLight final : public Helper {
public:
    WaveLight(Surroundings& around, ThingState& who, bool of_stronger_one) : Helper(around, &who), of_stronger_one_(of_stronger_one) {}
    bool enter() override;

private:
    void behave() override;
    bool of_stronger_one_;
};

class YamchaWave final : public Shot {
public:
    YamchaWave(Surroundings& around, ThingState& who, Body::Pair from) : Shot(around, who), from_(from) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    Body::Pair from_;
};

}  // namespace game
