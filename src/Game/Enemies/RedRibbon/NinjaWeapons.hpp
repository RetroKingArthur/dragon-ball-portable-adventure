#pragma once
// What the Ninja throws, also when the player is the Ninja, and what he leaves behind.
#include "Game/Things/Shots.hpp"

namespace game {

// A star or a knife. A guard can send it back; what it does not hit falls down or stays where it is, and blinks until it goes.
class ThrownBlade final : public Shot {
public:
    enum class Kind : std::uint8_t { star, knife };
    ThrownBlade(Surroundings& around, ThingState& thrower, Kind kind, Body::Pair from) : Shot(around, thrower), kind_(kind), from_(from) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void fly_off();
    int angle_downwards();
    void fly_back(ThingState& other);
    void fly();
    void begin_to_fall();
    void fall();
    void blink();

    Kind kind_;
    Body::Pair from_;
    bool falls_ = false;
};

// The large blade that comes back
class ReturningBlade final : public Shot {
public:
    // `charge`: how strong it is when the player throws it, 0 to 3. The weaker ones do not come back.
    ReturningBlade(Surroundings& around, ThingState& thrower, int charge) : Shot(around, thrower), charge_(charge) {}
    bool enter() override;

private:
    enum Way : std::int16_t { goes = 0, slows_down = 1, comes_back = 2 };  // in `timer`

    void behave() override;
    void strike_as_enemys(int number, const ThingState* thrower);
    void be_as_strong_as_charged();
    bool has_reached(bool on_the_way_back);
    int charge_;
};

// A piece of wood is there instead of him when he was hit hard
class WoodInstead final : public Helper {
public:
    WoodInstead(Surroundings& around, ThingState& ninja) : Helper(around, &ninja) {}
    bool enter() override;

private:
    void behave() override;
};

// The stone he hides behind
class HidingPlace final : public Helper {
public:
    HidingPlace(Surroundings& around, ThingState& ninja) : Helper(around, &ninja) {}
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
