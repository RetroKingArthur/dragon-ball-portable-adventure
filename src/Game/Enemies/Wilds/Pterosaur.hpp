#pragma once
// Flies to and fro, or straight on. When somebody is below it, it dives at him or drops a bomb.
#include "Game/Enemies/Enemy.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class Pterosaur final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    // 1 to 3 carry a bomb; 0 to 2 turn at the ends of their way
    enum Variant : int { dives = 0, last_that_turns = 2, last_that_patrols = 3 };
    // It has attacked, and waits until it turns. That also lets the bomb go.
    void set_attacked(bool has) { it().more().own_28 = has; }
    bool has_attacked() { return it().more().own_28; }
    bool patrols() { return it().variant <= last_that_patrols; }

    void recover() override { begin_to_return(); }
    void begin_to_fly();
    void fly();
    void patrol();
    bool can_dive(int left, int right);
    void begin_to_aim();
    void aim();
    void dive();
    void begin_to_pass();
    void pass();
    void begin_to_return();
    void go_back();
};

class PterosaurBomb final : public Bomb {
public:
    // Where it hangs, in pixels: behind the one who carries it, and below
    PterosaurBomb(Surroundings& around, ThingState& carrier, Body::Pair from) : Bomb(around, carrier), from_(from) {}
    bool enter() override;

private:
    void hang() override;
    void fall() override;
    void explode() override;
    void drop();

    Body::Pair from_;
};

}  // namespace game
