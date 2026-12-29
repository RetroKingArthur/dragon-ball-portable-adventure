#pragma once
// A sign where Goku can use his pole before it is really his.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class PoleHint final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void leave() override;

private:
    void watch();
    void take_pole_away();
};

}  // namespace game
