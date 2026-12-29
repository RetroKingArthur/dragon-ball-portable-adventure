#pragma once
// Walks about and leaps at whoever comes near.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Wolf final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { goes_about = 0, walks_on = 1, comes_near = 2, stays = 3 };
    enum Step : int { waits = 0, walks = 1, walks_back = 2, crouches = 3, rises = 4, flies = 5, comes_down = 6, has_landed = 7 };
    static constexpr int far = 99;  // to walk

    // It comes near only once, and stays there then
    void has_come() { it().more().own_28 = true; }

    void recover() override { begin_to_wait(); }
    bool wants_to_leap(int time, int mask);
    void choose();
    void choose_near();
    void choose_what_follows();

    void begin_to_wait();
    void wait();
    void begin_to_walk(int times);
    void walk();
    void begin_to_approach();
    void approach();
    void begin_to_leap();
    void leap();
    void land_when_down();
    void begin_to_fall();
    void fall();
};

}  // namespace game
