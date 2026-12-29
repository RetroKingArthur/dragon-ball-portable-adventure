#pragma once
// Where the camera looks while he plays: at him, and towards the opponent if there is one.
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Surroundings.hpp"

namespace game {

class PlayerView {
public:
    explicit PlayerView(Surroundings& around) : around_(around) {}
    // An opponent who is gone is forgotten
    void forget(PlayerState& player);
    void follow(PlayerState& player);

private:
    Surroundings& around_;
};

}  // namespace game
