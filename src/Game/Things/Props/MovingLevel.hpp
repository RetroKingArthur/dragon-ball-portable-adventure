#pragma once
// Levels that move by themselves: the camera goes on, and everybody has to go with it.
#include "Game/Levels/Limits.hpp"
#include "Game/Things/PlacedThing.hpp"

namespace game {

class MovingLimits final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    void go_on();
    void go_on_until_the_end();
    // Others have laid their own limits on top: then it waits
    int cameras_ = 0;
    int movements_ = 0;
};

// Such a level that has no end: from the right edge it goes back to the beginning, and nobody sees it
class EndlessLevel final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    void watch();
    void go_back();
    bool has_begun_to_move_ = false;
};

}  // namespace game
