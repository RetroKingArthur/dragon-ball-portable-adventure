#pragma once
// The guard of the pirates' cave: walks or hovers up to the player, has two blades, a gun in its arm and throws flames.
#include "Game/Enemies/PilafsMachines/WarMachine.hpp"

namespace game {

class PirateRobot final : public WarMachine {
public:
    using WarMachine::WarMachine;
    bool enter() override;

private:
    enum Step : int {
        stands_there = 0, hops = 1, crouches = 3, rises = 4, falls = 6, has_landed = 7, gets_ready_to_run = 8, runs = 9, stops = 10, takes_aim = 11, shoots = 12, has_shot = 13,
        lights_flame = 14, sends_flames = 15, has_sent = 16, lifts_blades = 17, turns_blades = 18, lowers_blades = 19, first_hit = 20, breaks = 22
    };

    const char* colours_of_fury() const override { return "pirate-robot"; }
    void recover() override { begin_to_wait(); }
    void guard() override;
    void lie_broken() override { it().flags.stays_when_far = false; }
    void choose();
    void choose_attack();
    void begin_attack(void (PirateRobot::*what)(), Step step);
    void end_attack();
    bool reaches_opponent() { return sees_opponent(-48, -24, 40, 40); }
    int way_to_opponent();  // in front of it

    // Some of its attacks it makes in the air
    bool hovers() { return it().more().own_30; }
    void rise_if_it_hovers();
    void begin_hovering(void (PirateRobot::*begin)());
    void keep_away(int distance);

    void begin_to_wait();
    void wait();
    void begin_to_hop(int times);  // below 0: back
    void hop();
    void begin_to_jump();
    void begin_to_fall();
    void jump();
    void steer_in_air();
    void land();
    void begin_to_run();
    void run();
    void hover_and_run();
    void begin_to_shoot();
    void shoot();
    void send_bullet();
    void begin_flames();
    void send_flames();
    void begin_to_swing();
    void swing();
};

}  // namespace game
