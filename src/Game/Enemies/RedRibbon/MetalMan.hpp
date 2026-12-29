#pragma once
// Slow and heavy. It charges, or fires from where it stands.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class MetalMan final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { goes_about = 0, stands = 1 };
    enum Step : int { waits = 0, walks = 1, walks_back = 2, takes_a_swing = 3, charges = 4, aims = 5, fires = 6, breaks = 11 };
    enum Flag : std::uint32_t { finds_its_way = 0x100, sometimes_finds_its_way = 0x200 };

    void recover() override;
    void choose_what_follows() { it().more().own_28 ? choose_near() : choose(); }
    void choose();
    void choose_near();
    bool sees_player() { return sees_opponent(0, -48, 56, 96); }

    void begin_to_wait();
    void wait();
    void begin_to_walk(bool back);
    void begin_to_run();
    void walk();
    void begin_to_charge();
    void charge();
    void strike_ground();
    void begin_to_fire();
    void fire();
    void begin_to_break();
    void break_up();
};

}  // namespace game
