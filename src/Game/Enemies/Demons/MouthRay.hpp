#pragma once
// The ray of the demon with the wings.
#include "Game/Things/Shots.hpp"

namespace game {

// It opens before him and then flies away from him. The player has it as well when he is this demon.
class MouthRay final : public Shot {
public:
    // `strength`: 0 to 3
    MouthRay(Surroundings& around, ThingState& who, int strength, Body::Pair from) : Shot(around, who), strength_(strength), from_(from) {}
    bool enter() override;

private:
    void behave() override;
    void strike_with(int number);
    bool goes_on_sending(const ThingState& who);
    void fly_away(const ThingState& who, int speed);

    int strength_;
    Body::Pair from_;
};

}  // namespace game
