#pragma once
// Numbers that rise where somebody is hit or something is won. There is room for 16, then the oldest one goes.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/Status/Course.hpp"
#include "Game/Things/Surroundings.hpp"

#include <array>

namespace game {

class RisingPoints final : public Screen {
public:
    RisingPoints(const ScreenTools& tools, const LevelCourse& course, Surroundings& around) : tools_(tools), course_(course), around_(around) {}

    bool step(const Input& input) override;

    // Both `place`s are those of whoever it is about, and `beside` and `down` are in pixels.
    // How much health a hit takes
    void show_hit(Body::Pair place, int beside, int down, int value, bool short_time, bool is_player);
    // Points, in tens. `in_front`: over everything, and it goes on while the level stands still
    void show_won(Body::Pair place, int beside, int down, int value, bool in_front);

private:
    struct Number {
        Body::Pair place;
        int speed = 0;
        std::array<int, 4> digits{};
        int time = 0;  // it still has
        bool is_hit = false;
        bool goes_on = false;
        bool in_front = false;
    };
    void add(Number number, int value);
    void move(Number& number) const;
    void draw(const Number& number) const;

    const ScreenTools& tools_;
    const LevelCourse& course_;
    Surroundings& around_;
    std::array<Number, 16> numbers_;
    std::size_t next_ = 0;
};

}  // namespace game
