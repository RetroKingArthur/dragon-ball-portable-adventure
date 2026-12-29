#pragma once
// What the devil throws and sends.
#include "Game/Things/Shots.hpp"

namespace game {

// The player can throw it too when he is the devil; then it depends on how long he has charged it
class SmallRay final : public Shot {
public:
    SmallRay(Surroundings& around, ThingState& who, int charge = 0) : Shot(around, who), charge_(charge) {}
    bool enter() override;

private:
    enum Kind : std::int16_t { goes_on = 0, ends_with_hit = 1, strikes_often = 2 };
    void give_strength();
    void behave() override;
    int charge_;
};

// Grows across the screen until it has hit somebody, and closes around him. Goku is let go, the others explode.
class DevilsRay final : public Shot {
public:
    using Shot::Shot;
    bool enter() override;
    void has_hit(ThingState& who);

private:
    enum class Does : std::uint8_t { grows, closes, closes_and_opens };
    void behave() override;
    void draw() override;
    void grow();
    void close();

    Does does_ = Does::grows;
    ThingSprite start_{};
    ThingSprite middle_{};
    ThingSprite end_{};
    int length_ = 0;   // in pieces
    int start_x_ = 0;  // in pixels
};

}  // namespace game
