#pragma once
// Hops or flies a little, shoots and fires missiles. Some have only a fuse, and explode when it has burnt down or when they are beaten.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Robot final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { hops_about = 0, flies_about = 1, comes_near = 3, stays = 4, watches = 5, jumps_in = 6 };
    enum Step : std::uint8_t {
        waits = 0, gets_ready = 1, rises = 2, turns_over = 3, comes_down = 4, has_landed = 5, comes_from_below = 6, flies = 7,
        lifts_arm = 10, shoots = 11, lowers_arm = 12, opens = 13, fires = 14, closes = 15
    };
    enum Flag : std::uint32_t {
        stops_shots = 0x100, is_bomb = 0x200, never_explodes = 0x400, only_finds_its_way = 0x800, also_finds_its_way = 0x1000, begins_below = 0x2000, jumps_once = 0x4000, safe_at_first = 0x8000
    };

    bool has(std::uint32_t flag) const { return (place().flags & flag) != 0; }
    bool has_fuse() const { return has(is_bomb) && !has(never_explodes); }
    void burn_down();
    bool is_burnt_down() { return has_fuse() && it().charge == 0; }
    bool sees_player() { return sees_opponent(24, -24, 180, 48); }
    void has_come() { it().more().own_28 = true; }
    bool still_comes() { return it().variant == comes_near && !it().more().own_28; }

    void recover() override { begin_to_wait(); }
    void choose_what_follows();
    void choose();
    void choose_coming();
    void choose_near();
    void choose_standing();
    void attack();
    void go_on_after_attack();

    void begin_to_wait();
    void wait();
    void begin_to_hop(bool back);
    void jump_off(bool back, int faster);
    void begin_to_fall();
    void hop();
    // 0: only a step, more: that far; back if it is less
    void begin_to_fly(int far);
    void fly();
    void begin_to_shoot();
    void shoot();
    void begin_to_fire(bool finds_its_way);
    void fire();
    void begin_to_break();
    void break_up();

    // Up from below the screen, once
    void begin_to_come_up();
    void come_up();
    // Up from a hole and down again, for ever
    void begin_to_jump_in();
    void jump_in();
    void begin_to_sink();
    bool is_back_in_hole();
};

}  // namespace game
