#pragma once
// The Kamehameha of Goku and Krillin when they are enemies: first a light in their hands, then the wave. It ends when the one who sends it is hit.
#include "Game/Things/Thing.hpp"

namespace game {

enum class WavePower : std::uint8_t { short_one = 0, longer = 1, beam = 2, wide_beam = 3 };

class TurtleWaveLight final : public Helper {
public:
    TurtleWaveLight(Surroundings& around, ThingState& who, WavePower power) : Helper(around, &who), power_(power) {}
    bool enter() override;

private:
    void behave() override;
    void let_go(ThingState& who);
    void begin_ray(int variant, int strike_number, int shake);
    void fly_away(const ThingState& who, int speed);
    WavePower power_;
};

// Grows until it goes across the screen
class TurtleWave final : public Helper {
public:
    TurtleWave(Surroundings& around, ThingState& who, bool is_wide) : Helper(around, &who), is_wide_(is_wide) {}
    bool enter() override;

private:
    enum class Part : std::uint8_t { begins, flows, ends };
    struct Looks {
        std::uint8_t end;  // at both ends of it
        std::uint8_t middle;
    };
    static Looks looks_of(bool is_wide, Part part);

    void behave() override;
    void draw() override;
    void show(Part part);

    bool is_wide_;
    Part part_ = Part::begins;
    ThingSprite end_{};
    ThingSprite middle_{};
    int length_ = 0;   // in pieces
    int start_x_ = 0;  // in pixels
};

}  // namespace game
