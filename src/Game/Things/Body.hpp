#pragma once
// The part of a thing that has a place: it moves, falls and touches. It knows nothing about who it belongs to.
#include "Game/Levels/Limits.hpp"

#include <cstdint>

namespace game {

inline constexpr int parts_of_pixel = 256;  // places and speeds are in these

// A piece of a line. Its length has 16 bits, as in the original: one below zero is very long.
struct Span {
    int start = 0;
    std::uint16_t length = 0;
    bool touches(const Span& other) const {
        return (start <= other.start && start + length >= other.start) || (start >= other.start && other.start + other.length >= start);
    }
};

struct Body {
    struct Pair {
        int x = 0;
        int y = 0;
        bool operator==(const Pair&) const = default;
    };
    Pair place;   // in the level
    Pair before;  // where it was in the step before
    Pair speed;   // for each step
    Pair acceleration;
    int gravity = 0;
    int fastest_fall = 0;
    Area box;     // around the place, in pixels, for floors and walls
    Area limits;  // it may not leave this part of the level, in pixels

    struct Contact {
        bool ground = false;
        bool ceiling = false;
        bool wall_ahead = false;
        bool wall_behind = false;
        bool inside = false;  // of a wall, for what moves through everything
    } contact;

    bool looks_left = false;
    bool falls = false;
    bool goes_through = false;  // walls and floors do not hold it, and it falls even on the ground
    bool is_still = false;      // its speeds do not count
    bool never_falls = false;
    // It does not stand on floors that are only passed upwards
    bool only_on_slopes = false;
    bool is_player = false;

    int x() const { return place.x >> 8; }  // in pixels
    int y() const { return place.y >> 8; }
    Area area() const { return {x() + box.left, y() + box.top, x() + box.right, y() + box.bottom}; }

    // Back inside, if it is outside
    void keep_in_limits();

    // Within one pixel of this area, `x` and `y` are its corner in the level
    bool is_at(int x, int y, int width, int height) const;
    // `other` has it in front of itself: in an area that begins `ahead` of its place and `down`
    bool is_in_front_of(const Body& other, int ahead, int down, int width, int height) const;
};

// A box whose corners may come in any order
Area sorted_box(int x1, int y1, int x2, int y2);

}  // namespace game
