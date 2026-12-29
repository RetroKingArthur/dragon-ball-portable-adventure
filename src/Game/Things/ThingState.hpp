#pragma once
// The numbers of everything that is in a level. A thing knows others by a name instead of a pointer.
#include "Game/Things/Body.hpp"
#include "Game/Things/Pictures/ThingSprite.hpp"

#include <cstddef>
#include <cstdint>

namespace game {

// Places on the screen, speeds and most numbers of a thing have 16 bits, as in the original: what is above is cut off
constexpr std::int16_t in_16_bits(int value) { return static_cast<std::int16_t>(value); }

struct Pair16 {
    std::int16_t x;
    std::int16_t y;
};

// Stands for another thing, or for none. `Surroundings` knows them.
enum class ThingName : std::uint32_t { nobody = 0 };

struct ThingState {
    enum class Kind : std::uint8_t {
        player = 0,
        placed = 1,  // from the list of the level
        helper = 2,  // made by somebody: shots, waves
        grip = 3,
        other_grip = 4,
        look = 5,  // only to be seen
    };
    enum Box : std::uint8_t { body_box, strike_box };

    struct Contact {
        bool ground : 1;
        bool ceiling : 1;
        bool wall_ahead : 1;
        bool wall_behind : 1;
        std::uint8_t inside : 4;  // of a wall, for what moves through everything; then all are set
        bool any() const { return ground || ceiling || wall_ahead || wall_behind || inside != 0; }
    };

    struct Flags {
        bool looks_left : 1;
        bool ended : 1;  // its animation
        bool repeats : 1;
        bool holds_still : 1;  // the animation
        bool dashes : 1;
        bool falls : 1;
        bool never_falls : 1;
        bool unused_7 : 1;
        bool goes_through : 1;  // walls and floors do not hold it, and it falls even on the ground
        bool no_hits : 1;       // neither hits nor is hit
        bool hidden : 1;
        bool is_still : 1;  // its speeds do not count
        bool belongs_to_scene : 1;
        bool shares_tiles : 1;
        bool goes_next : 1;  // with the next step
        bool gone : 1;
        bool stays_when_far : 1;
        bool guards : 1;
        bool has_struck : 1;
        bool strikes_now : 1;  // counts as `has_struck` when all hits have been looked at
        bool only_on_slopes : 1;
        bool has_palette : 1;  // of its own, to be given back
        bool goes_with_owner : 1;
        bool picture_was_lost : 1;
        bool passes_things : 1;
        bool ends_with_level : 1;
        bool may_fall_out : 1;  // of the level
        bool never_stops : 1;
        bool uses_strike : 1;  // the box that has met another one is the one that strikes
        bool unused_29 : 1;
        bool strikes : 1;
        bool can_be_struck : 1;
    };

    Kind kind;
    Contact contact;
    std::int16_t age;  // of the animation, in 1/16 steps
    std::int16_t timer;  // these two are free for each behaviour
    std::int16_t count;
    Flags flags;
    std::uint32_t more_flags;      // see PlacedFlags and PlayerFlags
    std::uint32_t unused_10[3];
    Body::Pair place;
    Body::Pair before;
    Pair16 speed;
    Pair16 acceleration;
    std::int16_t gravity;
    std::int16_t fastest_fall;
    std::int8_t power;
    std::int8_t defence;
    std::int8_t shots;  // of the player: which of his places for shots comes next
    std::int8_t charge;  // of a shot or wave: 0 to 3
    std::int8_t shake_x;
    std::int8_t shake_y;
    std::int16_t extra_power[2];  // these for each box
    std::int16_t push_x[2];
    std::int16_t push_y[2];
    std::uint16_t unused_4a;
    std::uint32_t nothing_from[2];  // see Touchable::Power
    std::uint32_t does[2];
    std::uint32_t unused_5c;
    ThingName owner;
    ThingName target;  // whom it has hit, or where it goes
    std::int8_t left, top, right, bottom;  // the box for walls and floors
    std::int16_t limits[4];
    ThingSprite sprite;

    int side() const { return flags.looks_left ? -1 : 1; }
    // A number for things that look to the right, turned round for the others
    int ahead(int distance) const { return flags.looks_left ? -distance : distance; }
    void look_at(const ThingState& other) { flags.looks_left = other.place.x <= place.x; }
    void set_speed(int x, int y) { speed = {static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)}; }
    void set_acceleration(int x, int y) { acceleration = {static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)}; }
    void set_box(const Area& box);
    void keep_in(const Area& space);
    void set_picture_box(Box which, const Area& box);  // until its animation sets it again
    // It gives up nothing any more: not seen, not touched
    void vanish() { flags.gone = flags.hidden = true; }

    Body body() const;
    // What can change while it moves
    void take(const Body& body);
    // The box of the picture in the level
    Area picture_box(Box which) const;
    // The one where it can be hit is, at least partly, in this area
    bool shows_in(int x, int y, int width, int height) const;
};
static_assert(offsetof(ThingState, nothing_from) == 0x4c && offsetof(ThingState, sprite) == 0x74 && sizeof(ThingState) == 0xa4);

// `value` comes nearer to 0 by `step`
int slowed(int value, int step);

}  // namespace game
