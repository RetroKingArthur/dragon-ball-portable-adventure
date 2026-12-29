#pragma once
// What lies or hovers in a level until the player takes it.
#include "Game/Things/PlacedThing.hpp"

#include <memory>

namespace game {

class FoundThing : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    void hit_by(ThingState& other) final;

protected:
    virtual void taken_by(PlayerState& who) = 0;
    void lie_down() {}

    // Only the player can touch it
    void wait_for_player();
    // Did it come while the game runs, from somebody who was beaten or a box?
    bool falls_out() { return !around_.level().flags.flies && place().list == ThingPlace::no_list; }
    void fall_out(int speed);

    void fall();
    // In a level without ground
    void hover();
    // What fell out disappears after a while
    void grow_old();

    // It cannot be had now, and comes again
    void stay_away();
    void disappear();
    // Points, if there are some for it
    void give_points(PlayerState& who, bool in_front);
    int worth() const { return place().extra[2] | place().extra[3] << 8; }
};

// Energy, a life, and what the small game of the rocks has
class Item final : public FoundThing {
public:
    using FoundThing::FoundThing;
    bool enter() override;

private:
    void taken_by(PlayerState& who) override;
    void lie();
    void jump_back_from_edges();
    void begin_to_lie();
    bool is_there_already();
    void give_energy(PlayerState& who);
    void make_invincible(PlayerState& who);
    void give_charge(PlayerState& who);
    void give_life(PlayerState& who);
};

// The figure of a character, who can be chosen from then on
class CharacterFigure final : public FoundThing {
public:
    using FoundThing::FoundThing;
    bool enter() override;

private:
    void taken_by(PlayerState& who) override;
    void lie();
};

// Something for the collection, or that makes the player stronger. A window shows it, and everybody else waits.
class NewThing final : public FoundThing {
public:
    using FoundThing::FoundThing;
    bool enter() override;

private:
    void taken_by(PlayerState& who) override;
    void lie();
    // Flies into the window
    void begin_to_fly();
    void fly();
    void arrive();
    void show_what_it_is();
    bool is_upgrade() const { return !is(PlacedKind::new_thing); }

    std::shared_ptr<bool> window_open_;
};

}  // namespace game
