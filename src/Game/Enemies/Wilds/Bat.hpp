#pragma once
// Flies beside the player, and dashes past him or swoops down.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Bat final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { comes_from_above = 0, stays_near = 1, stays_at_its_place = 2 };
    enum Step : int { flies = 0, strikes = 1, draws_back = 2 };

    void recover() override { begin_anew(); }
    void begin_anew();
    void begin_to(void (Bat::*what)(), Step step);
    void begin_to_dash();
    void dash();
    void begin_to_stay_near();
    void stay_near();
    void begin_to_stay_at_place();
    void stay_at_place();
    void begin_to_swoop();
    void swoop();

    // Towards a place, unless it is not further away than `near`. True if it is there.
    struct Drift {
        int near;  // pixels
        int by;
        int fastest;
        int slows_down;
    };
    bool drift_to(int x, const Drift& how);
    bool sink_to(int y, int near, int by);
};

}  // namespace game
