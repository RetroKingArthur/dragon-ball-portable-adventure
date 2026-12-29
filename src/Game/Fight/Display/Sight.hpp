#pragma once
// What camera, beams, bars and effects see of the two who fight.
#include <cstdint>

namespace game {

struct FighterSight {
    int character = 0;
    int x = 0;  // in 1/256 pixels
    int y = 0;
    bool looks_right = false;
    bool in_air = false;
    int weight = 0;  // the camera and the pushing follow the heavier one
    int shake = 0;   // which one, see shakes.hpp
    int shake_left = 0;
    int look = 0;    // which of his colours
    int health = 0;
    int guard = 0;         // 16 is all
    int energy = 0;        // for great attacks, 256 for one
    int energy_cells = 0;  // so many have room
    int charge = 0;        // for a wave, 256 for one level
    bool energy_flashes = false;
    // What the boxes have found in this step
    bool guards_blow = false;
    bool turns_blow_away = false;
    bool is_hit = false;
    bool is_thrown_up = false;
    bool is_hit_in_air = false;
    bool lies_down = false;
    int age = 0;     // of what he does now, in steps
    static constexpr int not_there = -3;  // as weight: neither pushes nor is followed
};

class FightSight {
public:
    virtual ~FightSight() = default;
    virtual FighterSight fighter(int side) const = 0;
    virtual bool stopped() const = 0;  // for a moment after a hit
    virtual int slowness() const = 0;     // speeds are halved so many times
    virtual int hits(int side) const = 0;  // in a row
    virtual bool paused() const = 0;
};

}  // namespace game
