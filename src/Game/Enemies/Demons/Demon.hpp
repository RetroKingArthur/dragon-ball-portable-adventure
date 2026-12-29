#pragma once
// Walks about its place, or comes near. It strikes several times in a row, throws fire and guards itself.
#include "Game/Enemies/Enemy.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class Demon final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { goes_about = 0, comes_once_it_sees_him = 1, comes_near = 2 };
    enum Step : int { waits = 0, walks = 1, walks_back = 2, falls = 3, reaches_back = 4, gathers = 5, throws = 6, has_thrown = 7, strikes = 8, has_struck = 9, looks_round = 10, guards = 11 };

    void recover() override { begin_to_wait(); }
    bool can_guard() const override { return true; }
    void guard() override;
    void keep_guard();

    void choose_what_follows();
    void choose();
    void choose_coming();
    void choose_near();
    void attack();
    int most_strikes() { return by_level(1, 2, 3, 3); }

    void begin_to_wait();
    void wait();
    void begin_to_walk(int far);  // back if it is less than 0
    void turn_and_walk(int far);
    void walk();
    void begin_to_fall();
    void fall();
    void begin_to_strike();
    void do_strikes();
    void begin_to_throw();
    void throw_fire();
};

class DemonFire final : public Shot {
public:
    DemonFire(Surroundings& around, ThingState& demon, Body::Pair speed) : Shot(around, demon), speed_(speed) {}
    bool enter() override;

private:
    void behave() override;
    Body::Pair speed_;
};

}  // namespace game
