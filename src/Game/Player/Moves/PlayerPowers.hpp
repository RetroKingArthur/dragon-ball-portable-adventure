#pragma once
#include "Game/Player/Player.hpp"

namespace game {

// What the moves of the characters send. Some of it the bosses have too. `charge`: 0 to 3
class PlayerPowers {
public:
    explicit PlayerPowers(Player& player) : player_(player) {}

    void send_beam(bool wide, Body::Pair from, int charge);
    void catch_somebody();  // with his last blow but one
    void send_flame(Body::Pair from, int way);
    void grab_with_arm(int charge);
    void lift_stone();
    void throw_stone();
    void send_small_rocket(Body::Pair speed);
    ThingState* send_huge_missile();
    void send_bats_laser(int charge);
    ThingState* send_devils_beam(int charge);
    ThingState* send_devils_ray();
    ThingState* send_large_shot(int charge);

private:
    template <class Shot, class... Args>
    ThingState* send(Args&&... args);

    Player& player_;
};

}  // namespace game
