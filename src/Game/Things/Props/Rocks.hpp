#pragma once
// What falls down in the small game of the rocks, and in some levels.
#include "Game/Things/PlacedThing.hpp"

namespace game {

// Breaks after some hits, and something may be in it
class Boulder final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void fall();
    // It is seen a moment after its mark
    bool waits_for_mark();
    void land();
    void blink();
    void break_up();
    void leave_something();
};

class Stone final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void fall();
    void begin_to_break();
};

// Where something will come down: it blinks at the lower edge of the screen
class FallingMark final : public Helper {
public:
    FallingMark(Surroundings& around, ThingState& maker, int beside) : Helper(around, &maker), beside_(beside) {}
    bool enter() override;

private:
    void behave() override;
    int beside_;
};

// On the ground below a boulder, until it lands
class BoulderShadow final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
