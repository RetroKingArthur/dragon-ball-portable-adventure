#pragma once
#include "Game/Player/Player.hpp"

namespace game {

// Jumps of every kind, falling, and dashes in the air
class PlayerAirMoves final : public PlayerPart {
public:
    using PlayerPart::PlayerPart;
    void begin(Act act) override;
    void step(Act act) override;

private:
    void begin_jump();
    void begin_high_jump();
    void begin_fall();
    void begin_jump_off_wall();
    void begin_dash();

    void jump();
    void high_jump();
    void fall();
    void jump_off_wall();
    void rise_on_pole();
    void dash();
    void slow_dash();

    // Who flaps gets weaker with the time
    void count_air_time();
    int push_off(int speed);
    // The upward way ends, and falling begins
    void turn_down(int speed);
    bool hits_ceiling();
    void charge_and_hum();
};

}  // namespace game
