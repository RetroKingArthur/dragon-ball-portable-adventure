#pragma once
// The metal sergeant: walks up, strikes the ground with both fists, and has missiles in his mouth. Once he is beaten he sends his fist off a last time.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class MetalBoss final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int { stands_there = 0, walks = 1, walks_back = 2, draws_back = 3, strikes = 4, opens_mouth = 5, shoots = 6, raises_fist = 7, sends_fist = 8, is_broken = 12, is_empty = 13 };

    void recover() override { begin_to_wait(); }
    void guard() override;
    void choose();
    void choose_attack();
    void start_still(void (MetalBoss::*what)(), Step step);
    void end_attack();
    // Up to three times in a row
    void choose_times(bool may_be_more);
    bool goes_on_striking();

    void begin_to_wait();
    void wait();
    void begin_to_walk(int speed, Step step);
    void walk();
    void begin_to_run();
    void run();
    void begin_to_strike();
    void draw_back();
    void strike_down();
    void draw_back_and_strike();
    void begin_to_shoot();
    void shoot();
    void begin_to_break();
    void break_down();
    void begin_last_strike();
    void send_fist();
    void do_nothing_more() {}
};

// Follows how he stands without it
class MetalHead final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

class MetalFist final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override {}
};

// Turns after the player as long as it flies
class MouthMissile final : public Shot {
public:
    MouthMissile(Surroundings& around, ThingState& who, Body::Pair from) : Shot(around, who), from_(from) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    int angle_to(const ThingState& goal);
    int speed_of(const ThingState* who);
    void go(int angle, int speed);
    Body::Pair from_;
};

}  // namespace game
