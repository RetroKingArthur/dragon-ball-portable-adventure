#pragma once
// The sky behind the flight at the end of the story
#include "Game/Levels/BandedSky.hpp"
#include "Game/Levels/PlacedThings.hpp"
#include "Game/Screens/Stage.hpp"

namespace game {

class FlightSky final : public EndingSky {
public:
    FlightSky(engine::Display& display, Level& level, PlacedThings& things) : display_(display), level_(level), things_(things) {}
    void begin() override;
    void move() override;
    void end() override;

private:
    engine::Display& display_;
    Level& level_;
    PlacedThings& things_;
    BandedSky sky_;
    bool there_ = false;
};

}  // namespace game
