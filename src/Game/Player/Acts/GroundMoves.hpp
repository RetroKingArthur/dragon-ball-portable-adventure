#pragma once
#include "Game/Player/Player.hpp"

namespace game {

// What the player does on the ground, on his cloud, and in the air if he flies: he stands, walks, runs, guards
class PlayerGroundMoves final : public PlayerPart {
public:
    using PlayerPart::PlayerPart;
    void begin(Act act) override;
    void step(Act act) override;

private:
    void begin_stand();
    void begin_hover();
    void begin_ride();
    void begin_run();
    void begin_skid();
    void begin_dash();
    void begin_hop_back();
    void begin_rush();

    void stand();
    bool sets_off();
    void look_while_standing();
    void hover();
    void guard();
    void ride();
    void walk();
    void raise_dust();
    void run();
    void skid();
    void dash();
    void hop_back();
    void rush();

    // True when another act has begun
    bool leaves_ground();
    bool guards();
    bool can_dash_back();
};

}  // namespace game
