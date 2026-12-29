#pragma once
// The ray of the missile in the air fight.
#include "Game/Things/Shots.hpp"

namespace game {

// The player can send it too when he is a bat
class GiantRay final : public Shot {
public:
    GiantRay(Surroundings& around, ThingState& shooter, int charge = 0) : Shot(around, shooter), charge_(charge) {}
    bool enter() override;

private:
    void behave() override;
    void draw() override;
    int charge_;
};

}  // namespace game
