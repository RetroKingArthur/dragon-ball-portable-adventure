#pragma once
// A block of the level that can be broken, some of them bit by bit.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class BreakableBlock final : public PlacedThing {
public:
    using PlacedThing::PlacedThing;
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    enum Flag : std::uint32_t { begins_again = 0x100, is_quiet = 0x200, is_of_stone = 0x400 };
    bool is(Flag flag) const { return (place().flags & flag) != 0; }
    int looks() const { return place().extra[3]; }
    void wait();
    void crumble();

    int hits_left_ = 0;
    int next_look_ = 1;  // of the block, see LevelMap::change_block
    bool is_broken_ = false;
};

}  // namespace game
