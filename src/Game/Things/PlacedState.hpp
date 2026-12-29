#pragma once
// The numbers of what stands in a level: enemies, items, doors.
#include "Game/Things/ThingState.hpp"

namespace game {

struct PlacedFlags {
    bool flung : 1;  // the hit was a hard one
    bool is_heavy : 1;     // a hit only pushes it back
    bool drops_weapon : 1;  // when the hit is over
    bool stands_firm : 1;  // a hit does not move it
    bool in_the_air : 1;
    bool unknown_5 : 1;
    bool keeps_being_hit : 1;
    bool has_caught : 1;  // the player
    bool catches : 1;
    bool cannot_turn : 1;
    bool is_machine : 1;
    bool is_boss : 1;
    bool ends_in_own_way : 1;  // when it is beaten
    bool counted : 1;  // among the beaten ones
    bool unknown_14 : 1;
    bool flies : 1;
    bool cannot_be_held : 1;
    bool is_solid : 1;  // for others, as a wall is
    bool is_made : 1;
    bool stops_shots : 1;
    bool flung_high : 1;
    bool hits_others_in_flight : 1;
    bool safe_from_ray : 1;
    bool counts_for_row : 1;  // of the one who made it
    bool never_dizzy : 1;
    std::uint8_t unknown_25 : 3;
    // Free for each kind
    bool own_28 : 1;
    bool own_29 : 1;
    bool own_30 : 1;
    bool own_31 : 1;
};
static_assert(sizeof(PlacedFlags) == 4);

struct PlacedState : ThingState {
    std::uint8_t saved_palette;  // while it flickers in other colours
    std::uint8_t step;           // of what it does; it has a look for each
    std::uint8_t level;          // how strong it is, 0 to 3
    std::uint8_t variant;
    std::uint8_t hits;  // in a row
    std::uint8_t unknown_a9;
    std::uint8_t unknown_aa;
    std::uint8_t guard_memory;  // steps until `guarded` is forgotten
    std::uint8_t guard_time;
    std::uint8_t shake_time;
    std::uint8_t guarded;  // how often, lately
    std::uint8_t hits_time;
    std::int16_t health;  // -1 once it is beaten
    std::int16_t stun;
    std::int16_t own_time;  // free for each kind
    Pair16 push;            // of the last hit
    std::uint8_t safe_time;
    std::uint8_t unused_bb;
    std::uint8_t path_step;  // these two also free for each kind
    std::uint8_t path_time;
    std::uint8_t stops_for;  // steps, after a hit
    std::uint8_t first_hit_step;
    std::uint32_t unused_c0[3];
    std::uint32_t held_looks;
    ThingName held_by;
    ThingName opponent;
    std::uint32_t unused_d8;
    std::uint32_t entry;  // its place in the list of the level, see ThingStore

    PlacedFlags& more() { return reinterpret_cast<PlacedFlags&>(more_flags); }
    const PlacedFlags& more() const { return reinterpret_cast<const PlacedFlags&>(more_flags); }
};
static_assert(sizeof(PlacedState) == 0xe0);

}  // namespace game
