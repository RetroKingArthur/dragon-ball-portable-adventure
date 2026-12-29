#pragma once
// Shoots, throws grenades or runs into the player with his bayonet, and looks around in between. Some flee when they are hurt.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Soldier final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { goes_about = 0, throws_and_flees = 1, comes_near = 2, stays = 3, watches = 4 };
    enum Step : int { waits = 0, looks = 1, goes = 2, goes_back = 3, falls = 4, takes_aim = 5, fires = 6, takes_grenade = 7, throws = 8, has_thrown = 9, lowers_head = 10, rushes = 11, stops = 12 };
    enum Flag : std::uint32_t { only_throws = 0x100, also_throws = 0x200, drops_nothing_special = 0x400, only_rushes = 0x800, also_rushes = 0x1000, throws_from_edge = 0x2000 };

    bool has(std::uint32_t flag) const { return (place().flags & flag) != 0; }
    void has_come() { it().more().own_28 = true; }
    bool flees() { return it().more().own_29; }
    // The first thing that a strong one does
    bool throws_first() { return it().more().own_31; }
    void leave_something() {
        if (!has(drops_nothing_special)) it().more().own_30 = true;
    }

    void recover() override { begin_to_wait(); }
    void drop_weapon() override;
    bool sees_player() { return sees_opponent(0, -48, 140, 64); }
    bool wants_to_attack(int time, int mask) { return (time & mask) == 0 && (it().level != 0 || chance(2) != 0) && sees_player(); }
    bool is_weak();

    void attack();
    void choose();
    void choose_near();
    void choose_what_follows();
    void throw_or_walk();

    void begin_to_wait();
    void wait();
    void begin_to_look_around();
    void look_around();
    void begin_to_walk(int times);
    void walk();
    void begin_to_approach();
    void approach();
    void begin_to_fall();
    void fall();
    void begin_to_flee();
    void flee();
    void begin_to_shoot();
    void shoot();
    void begin_to_throw();
    void throw_grenade();
    void begin_to_rush();
    void rush();
};

}  // namespace game
