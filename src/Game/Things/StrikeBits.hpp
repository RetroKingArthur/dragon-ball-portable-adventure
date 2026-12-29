#pragma once
// What a strike does to whom it hits, besides taking health. Bits of `does`; those of `nothing_from` keep the same ones off.
#include <cstdint>

namespace game::strikes {

enum Bits : std::uint32_t {
    hard = 0x8,  // who is hit is flung away
    burns = 0x40,
    freezes = 0x100,
    no_stun = 0x200,
    can_be_caught = 0x400,  // of a body
    sends_bullets_back = 0x800,
    sends_missiles_back = 0x1000,
    makes_dizzy = 0x2000,
    dooms = 0x4000,  // the devil's ray
    hurts_and_makes_dizzy = 0x8000,
    many = 0x40000,  // of many quick ones
    is_shot = 0x80000,
    of_grip = 0x100000,  // or of a wave
    flings_at_others = 0x200000,
    can_hit_again = 0x400000,  // who falls can be hit by the next one too
    does_nothing = 0x800000,
    turns_round = 0x1000000,
    hides = 0x2000000,
    shakes_level = 0x8000000,
    flashes = 0x10000000,
};

}  // namespace game::strikes
