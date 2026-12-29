#pragma once
// The weapon of somebody who was hit. It flies away, jumps up once and blinks until it is out of the picture.
#include "Game/Things/Thing.hpp"

namespace game {

class DroppedWeapon final : public Helper {
public:
    enum class Kind : std::uint8_t { sword, pistol, gun, large_sword };
    DroppedWeapon(Surroundings& around, ThingState& owner, Kind kind) : Helper(around, &owner), kind_(kind) {}
    bool enter() override;

private:
    void behave() override;
    engine::AnimationName look() const;
    Kind kind_;
};

}  // namespace game
