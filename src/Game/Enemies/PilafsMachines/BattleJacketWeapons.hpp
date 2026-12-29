#pragma once
// What the battle jacket shoots with, some of it also when the player wears it.
#include "Game/Things/Shots.hpp"

namespace game {

class BattleJacket;

// Where its next small missile will go. It follows the player as long as the jacket aims.
class AimMark final : public Shot {
public:
    AimMark(Surroundings& around, ThingState& shooter, const BattleJacket& jacket) : Shot(around, shooter), jacket_(jacket) {}
    bool enter() override;

private:
    void behave() override;
    const BattleJacket& jacket_;  // only as long as it has an owner
};

// Flies to a mark and explodes there
class SmallMissile final : public Shot {
public:
    struct Plan {
        Body::Pair speed;
        bool is_fast = false;  // half as long on its way
    };
    SmallMissile(Surroundings& around, ThingState& shooter, const Plan& plan) : Shot(around, shooter), plan_(plan) {}
    bool enter() override;

private:
    void behave() override;
    Plan plan_;
};

class Shell final : public Shot {
public:
    struct Plan {
        Body::Pair from;
        Body::Pair speed;
    };
    Shell(Surroundings& around, ThingState& shooter, const Plan& plan) : Shot(around, shooter), plan_(plan) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    Plan plan_;
};

// Rises out of the picture, comes down on somebody, and its light strikes everybody. Who hits it hard enough while it rises sends it back to the jacket.
class BigMissile final : public Shot {
public:
    BigMissile(Surroundings& around, ThingState& shooter, Body::Pair from, BattleJacket* jacket) : Shot(around, shooter), from_(from), jacket_(jacket) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    enum class Way : std::uint8_t { rises, comes_down, rises_again, falls_back, shines };
    void behave() override;
    void begin_to_rise(Way way, int speed);
    void begin_to_come_down();
    void begin_to_fall_back();
    void come_down();
    void fall_back();
    void begin_to_shine();
    void shine();
    void flash_beside(int distance);
    void fade(bool to_white, int speed);
    bool has_strong_shooter();
    bool is_above_screen() { return me().sprite.y < -48; }

    Body::Pair from_;
    BattleJacket* jacket_;  // nullptr if it is the player's; only as long as it has an owner
    Way way_ = Way::rises;
    int colours_ = 0;  // a palette
};

// Keeps the colours of its light until the player is far away
class LightColours final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override {}
};

class BigMissileShadow final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
