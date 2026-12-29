#pragma once
// Friends who only stand there and look at the player, and a stone with a ribbon.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class Bystander final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    bool give_own_picture();
    void watch() { look_at_player(); }
    void stand() {}
};

}  // namespace game
