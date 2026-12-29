#pragma once
// What Goku and Krillin have in common as enemies: they hop, jump after the player, kick in the air and send the Kamehameha.
#include "Game/Enemies/Boss.hpp"
#include "Game/Enemies/Fighters/TurtleWave.hpp"

namespace game {

class TurtleStudent : public Boss {
public:
    using Boss::Boss;

protected:
    enum Step : int {
        stands_there = 0, runs = 4, crouches = 7, rises = 8, turns_over = 9, comes_down = 10, has_landed = 11, first_strike = 15, second_strike = 16, third_strike = 17,
        gathers = 44, holds = 45, lets_go = 46, sends = 47, has_sent = 48, hops = 57, lands_from_hop = 58, hops_back = 59, lands_from_hop_back = 60, gets_ready = 75
    };
    static constexpr int leaps = 200;  // sounds
    static constexpr int hops_up = 202;
    static constexpr int comes_to_ground = 203;
    static constexpr int swings = 300;
    static constexpr int swings_again = 301;
    static constexpr int swings_hard = 302;

    // The one of the later level is stronger
    bool is_strong() const { return place().colour != 0; }
    virtual const char* colours_of_fury() const = 0;
    virtual void choose() = 0;
    // All that a jump does besides; false if he does something else now
    virtual bool act_in_air() = 0;

    void recover() override { begin_to_wait(); }
    void begin_to_wait();
    void begin_to_walk(int step, int speed);
    virtual bool attacks_on_his_way() { return false; }

    template <class Kind>
    void begin_attack(void (Kind::*what)(), int step) {
        weigh_as_usual();
        start(what, step);
        look_at_player();
        it().more().stands_firm = true;
    }
    void end_attack();  // and does the next thing
    void strike_with(int number, int sound);

    void leave_ground_by_hop(int speed, int up);
    void hop();
    virtual void end_hop() { choose(); }

    void begin_to_jump(int which);
    void begin_to_fall();
    void jump();
    virtual void leave_ground() = 0;
    virtual int jump_when_he_falls() const { return 0; }  // one of those that each kind has
    // To where the player is; nearer than `near` he slows down
    void jump_towards(int fastest);
    void steer_to_opponent(int near, int not_far);

    void end_kick_on_ground();
    void end_kick_in_air();

    void begin_to_send(WavePower power, int steps);
    void send();
    virtual bool turns_while_he_gathers() const { return false; }
    virtual void wait_nearby() = 0;  // the player may come too near while he waits

    WavePower power_ = WavePower::beam;

private:
    void wait();
    void walk();
};

}  // namespace game
