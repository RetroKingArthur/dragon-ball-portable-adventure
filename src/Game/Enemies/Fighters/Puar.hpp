#pragma once
// Floats beside Yamcha, cheers when he does well, and flies off to drop something. Nobody can strike him.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class Puar final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    enum Step : int { floats = 0, cheers = 1, is_afraid = 2, gives_up = 3, talks = 4 };
    PlacedState* friend_of_his() { return static_cast<PlacedState*>(owner()); }
    static bool is_hit(const PlacedState& who) { return who.step >= who.first_hit_step && who.step <= who.first_hit_step + 6; }

    void begin_floating(void (Puar::*what)(), Step step);
    void come_in();
    void begin_to_go_along();
    void go_along();
    void stay_near(const PlacedState& who);
    void keep_height(const PlacedState& who);
    bool wants_to_fly_off(const PlacedState& who);
    void begin_to_cheer(const PlacedState& who);
    void cheer();
    void be_afraid();
    void begin_to_end();
    void end();
    void begin_to_fly_off();
    void fly_off();
    void fly_back(const PlacedState* who);
    void fly_at_height();
};

}  // namespace game
