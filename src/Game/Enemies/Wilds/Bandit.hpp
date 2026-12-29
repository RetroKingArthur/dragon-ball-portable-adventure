#pragma once
// With a sword or a pistol.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Bandit final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { paces = 0, walks_about = 1, comes_near = 3, watches = 5 };
    enum Step : std::uint8_t { waits = 0, goes = 1, goes_back = 2, crouches = 3, jumps = 4, rises = 5, comes_down = 6, has_landed = 7, takes_aim = 8, strikes = 9, puts_away = 10 };

    // Near enough, for those that come near
    void has_come() {
        if (it().variant == comes_near) it().more().own_28 = true;
    }
    bool has_sword() const { return is(PlacedKind::bandit); }
    void recover() override { begin_anew(); }
    void drop_weapon() override;
    // Now and then it looks whether it can
    bool is_time() { return ++it().timer > by_level(48, 24, 16, 8); }
    bool can_attack();
    void attack();
    void attack_in_time();
    void attack_sometimes();

    void begin_anew();
    void wait();
    void begin_to_pace();
    void pace();
    void begin_to_walk();
    void walk();
    void begin_to_approach();
    void approach();
    void begin_to_stalk();
    void stride(Step step, int speed);
    void stalk();
    void begin_to_jump();
    void jump();
    void begin_to_fall();
    void land();
    void begin_to_slash();
    void slash();
    void get_ready();
    void begin_to_leap();
    void leap();
    void end_slash();
    void step_back();
    void begin_to_shoot();
    void shoot();
};

}  // namespace game
