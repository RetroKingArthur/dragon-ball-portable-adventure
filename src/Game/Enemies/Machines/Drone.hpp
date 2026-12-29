#pragma once
// A small machine that flies round the player and shoots at him, dashes past him, or only guards its place.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Drone final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { circles = 0, moves_about = 2, goes_to_and_fro = 3, goes_up_and_down = 4, stays = 5 };
    enum Step : int { flies = 0, shoots_ahead = 1, shoots_down = 2 };
    enum Flag : std::uint32_t { stays_with_him = 0x100, safe_at_first = 0x200 };

    // The variants from `goes_to_and_fro` on
    bool has_own_way() { return it().variant >= goes_to_and_fro && it().variant <= stays; }
    void recover() override;
    void begin_own_way();
    void choose_what_follows() { has_own_way() ? begin_own_way() : choose(); }
    void choose();

    void begin_to(void (Drone::*what)());
    // The same, with an eye on the player from now on
    void begin_near(void (Drone::*what)());
    void begin_to_wait();
    void wait();
    void begin_to_come();
    void come();
    void begin_to_circle();
    void circle();
    void begin_to_move();
    void move_on();
    void begin_to_dash();
    void dash();
    void go_to_and_fro();
    void go_up_and_down();
    void stay();
    void begin_to_shoot();
    void shoot();
    bool shoots_by_chance();
    void begin_to_break();
    void break_up();

    bool has_come_ = false;
};

}  // namespace game
