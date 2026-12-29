#pragma once
// Floors, ceilings and walls, and what they do to a body that runs into them.
#include "Game/Levels/LevelMap.hpp"
#include "Game/Things/Body.hpp"

#include <span>
#include <vector>

namespace game {

class Ground {
public:
    explicit Ground(const LevelMap& map) : map_(map) {}

    // Takes from `things`, whose bodies are as solid as a wall, those that are in the way of this body. They count until the next call.
    void look_around(const Body& body, std::span<const Area> things);
    void look_past_things() { near_.clear(); }

    // Moves the body out of what it ran into, and notes what it touches. Its limits are walls too, for it and for all questions that follow.
    void stop(Body& body);

    bool touches_anything(const Body& body);
    enum Below : std::uint8_t { right = 1, middle = 2, left = 4 };
    // A little below its feet
    int ground_below(const Body& body) const;
    bool wall_ahead(const Body& body, int distance, int down) const;
    // 0 if both feet stand or neither: 1 to 3 when the left foot is in the air, the higher the deeper; 4 to 6 for the right one, the higher the less deep
    int slope_below(const Body& body);

private:
    class Collision;
    GroundPoint at(int x, int y) const;
    GroundPoint on_map(int x, int y) const;
    bool is_something(int x, int y) const;

    const LevelMap& map_;
    Area limits_;
    std::vector<Area> near_;
};

}  // namespace game
