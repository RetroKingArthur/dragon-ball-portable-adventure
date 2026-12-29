#pragma once
// Hops and jumps about, onto the player or behind him, and strikes from the ground and from the air.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Imp final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { goes_about = 0, comes_near = 1, flies_at_first = 2 };
    enum Step : int { waits = 0, hops = 1, hops_on = 2, has_hopped = 3, crouches = 4, jumps = 5, has_landed = 6, flies = 7, takes_a_swing = 8, strikes = 9, stands_after = 10 };
    enum class Jump : std::uint8_t { onto_him, behind_him, straight_up };

    void recover() override { begin_to_wait(); }
    void choose_what_follows();
    void choose();
    void choose_coming();
    void choose_near();
    bool sees_player() { return sees_opponent(-8, -24, 48, 48); }
    bool still_comes() { return it().variant == comes_near && !it().more().own_28; }

    void begin_to_wait();
    void wait();
    void begin_to_hop(bool back);
    void hop();
    void begin_to_jump(Jump kind);
    void jump_off(Jump kind);
    void jump();
    void begin_to_fall();
    void begin_to_fly();
    void fly();
    void begin_to_strike();
    void do_strikes();
};

}  // namespace game
