#pragma once
// A part of the level that is closed for a fight: nobody leaves it until enough enemies are beaten, or for some time.
#include "Game/Levels/Level.hpp"
#include "Game/Things/PlacedThing.hpp"

namespace game {

class ClosedFight final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void leave() override;

private:
    enum Flag : std::uint32_t {
        closes_at_once = 0x100,
        opens_at_once = 0x200,
        for_some_time = 0x400,
        never_opens = 0x800,
        edges_do_not_jump = 0x1000,
        down_to_ground = 0x2000,
        // It waits until somebody of these groups is beaten
        after_first_group = 0x4000,
        after_second_group = 0x8000,
        then_to_the_left = 0x10000,
        keeps_count = 0x20000,
        closes_in_scene = 0x40000,
        around_the_screen = 0x80000,
        holds_the_screen = 0x100000,
        shows_no_way = 0x200000,
        gives_no_alert = 0x400000,
        same_ground_for_all = 0x800000,
    };
    bool has(Flag flag) const { return (place().flags & flag) != 0; }
    // The edges as the list of the level has them. Beside the screen they can be negative.
    Area edges() const;
    // For the camera and for those who move
    struct Both {
        Area camera;
        Area movement;
    };
    Both goals();
    // The edges begin not too far from where they will be, so that it does not take long
    Area begins_from(const Area& now);
    Area screen();

    void watch();
    void wait_or_open();
    bool is_ready_to_close();
    bool is_won();
    void close();
    void open();

    bool can_close_ = false;
    int seconds_ = 0;
    int steps_ = 0;
};

}  // namespace game
