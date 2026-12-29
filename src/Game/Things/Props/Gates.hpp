#pragma once
// Where the player comes into a level, and where he leaves it.
#include "Game/Things/PlacedThing.hpp"

namespace game {

// Puts him to his place, and sets the clock, the music and the scene that comes first
class Entrance final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    enum Flag : std::uint32_t {
        looks_left = 0x100,
        on_cloud = 0x200,
        // Who loses does not lose a life, but goes back to the level before; `here`: to this one
        loser_goes_back = 0x400,
        may_fall = 0x800,
        loser_goes_back_here = 0x1000,
        clock_starts_anew = 0x2000,
    };
    bool has(Flag flag) const { return (place().flags & flag) != 0; }
    void hold_camera();
    void set_clock();
    void bring_player();
    void choose_scene();
    void start_music();
    void end() {
        it().health = 0;
        it().flags.gone = true;
    }
    void wait_for_picture();
};

class Exit final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;

private:
    enum Flag : std::uint32_t {
        // The scene that follows does not go on in another level
        ends_with_scene = 0x100,
        only_with_up = 0x200,
        to_fight = 0x400,
        ends_for_goku = 0x800,
        next_of_parade = 0x1000,
        is_seen = 0x2000,
        not_for_goku = 0x4000,
    };
    bool has(Flag flag) const { return (place().flags & flag) != 0; }
    bool is_reached();
    void wait_for_player();
    void lead_away();
    void lead_on_in_parade();
};

}  // namespace game
