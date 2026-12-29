#pragma once
// A ball that rolls towards the player and fills the way. Some only fall.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class IronBall final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { to_the_right = 0, to_the_left = 1, only_falls = 2 };
    bool can_recover() const override { return false; }
    // It stays as long as the player is in its part of the level
    void watch_player();
    void fall_faster();
    void begin_to_roll();
    void roll();
    void begin_to_fall();
    void fall();
    void begin_to_bounce();
    void bounce();
};

// Nobody passes it
class IronBallWall final : public Helper {
public:
    IronBallWall(Surroundings& around, ThingState* ball, bool is_deep) : Helper(around, ball), is_deep_(is_deep) {}
    bool enter() override;

private:
    void behave() override;
    bool is_deep_;
};

}  // namespace game
