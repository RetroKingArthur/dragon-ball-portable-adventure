#pragma once
// What Pilaf's machines shoot and throw. The player can do it as well when he is one of them.
#include "Game/Things/Shots.hpp"

namespace game {

// The light at the muzzle, as long as the machine is in this step
class MuzzleFlame final : public Shot {
public:
    struct Plan {
        Body::Pair from;  // the machine, in pixels
        int step = 0;
        int order = 16;
    };
    MuzzleFlame(Surroundings& around, ThingState& machine, const Plan& plan) : Shot(around, machine), plan_(plan) {}
    bool enter() override;

private:
    void behave() override;
    Plan plan_;
};

class FlameBall final : public Shot {
public:
    enum class Kind : std::uint8_t { fire = 0, other_fire = 1, spark = 2 };  // a spark hurts nobody
    struct Plan {
        Body::Pair from;
        Kind kind = Kind::fire;
        int strike = 0;
        int steepest = 0;  // upwards, see engine::full_turn
        int speed = 0;     // half of them are faster
        bool flickers = false;  // it burns only in every other moment
    };
    FlameBall(Surroundings& around, ThingState& machine, const Plan& plan) : Shot(around, machine), plan_(plan) {}
    bool enter() override;

private:
    void behave() override;
    bool look_as_players();
    bool look_as_enemys();
    Body::Pair way_to_goal();
    void aim();
    void stray();
    Plan plan_;
};

// Falls, jumps on the ground, blinks and explodes
class RoundBomb final : public Shot {
public:
    struct Plan {
        Body::Pair from;
        Body::Pair speed;
    };
    RoundBomb(Surroundings& around, ThingState& machine, const Plan& plan) : Shot(around, machine), plan_(plan) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void touch_ground();
    void burn_down();
    Plan plan_;
};

}  // namespace game
