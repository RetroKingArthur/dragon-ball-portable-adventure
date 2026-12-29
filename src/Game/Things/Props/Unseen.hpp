#pragma once
// Places in a level where something happens to those who come there.
#include "Game/Things/PlacedThing.hpp"

namespace game {

// Hurts whoever touches it
class HurtingPlace final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    void rest_after_hit();
};

// Shows where the level goes on, once
class WaySign final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    enum Flag : std::uint32_t { to_the_left = 0x100, only_alert = 0x200 };
    void wait_for_player();
};

}  // namespace game
