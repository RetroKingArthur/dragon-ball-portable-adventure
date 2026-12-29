#pragma once
// The box of somebody that has hit, seen by the one who is hit.
#include "Game/Things/ThingState.hpp"

namespace game {

struct Blow {
    explicit Blow(ThingState& from) : Blow(from, from.kind == ThingState::Kind::grip || from.flags.uses_strike ? ThingState::strike_box : ThingState::body_box) {}
    Blow(ThingState& from, ThingState::Box with) : by(from), box(with) {}
    bool does(std::uint32_t what) const { return (by.does[box] & what) != 0; }  // strikes::Bits
    int power() const { return by.extra_power[box]; }

    ThingState& by;
    ThingState::Box box;
};

}  // namespace game
