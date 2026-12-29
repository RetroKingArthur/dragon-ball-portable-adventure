#pragma once
// Spikes that come out of the ground: again and again, when somebody comes near, or after somebody has stepped on them.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class Spikes final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    void begin_timed();
    void come_in_turn();
    void wait_for_somebody_near();
    void wait_for_step();
    // How far they are in their turn, in steps
    int phase();
    // Counts the time until they come, once it runs. True when it runs.
    bool counts_down(int step_out);
    void start_count();
    void come_out(int step);
    // They stay out for a while, then the next step begins
    void stay_out(int next);
};

}  // namespace game
