#pragma once
// Vanishes and comes up elsewhere, sends lightning, and a whole storm of it.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class BigDemon final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int { stands_there = 0, vanishes = 1, comes_back = 2, draws_back = 3, strikes = 4, has_struck = 5, gets_ready = 6, gathers = 7, sends = 8, has_sent = 9 };
    // What he does when he is there again
    enum class Then : std::uint8_t { goes_on, goes_on_too, attacks, strikes, sends, storms };

    void recover() override { begin_to_wait(); }
    void guard() override;
    void choose();
    void choose_attack();
    void begin_attack(void (BigDemon::*what)(), Step step);
    void end_attack();
    void rest();

    void come_in();
    void begin_to_wait();
    void wait();
    void begin_to_vanish(int far, Then then);
    void vanish_behind_or_before(Then then);
    void vanish_and_return();
    void go_on_with(Then then);
    void begin_to_strike();
    void draw_back_and_strike();
    void begin_to_send();
    void send();
    void send_one();
    void begin_storm();
    void storm();
    void begin_to_gather();
};

class Lightning final : public Shot {
public:
    struct Plan {
        Body::Pair from;
        Body::Pair speed;
        Body::Pair acceleration;
        int strike;
    };
    Lightning(Surroundings& around, ThingState& who, const Plan& plan) : Shot(around, who), plan_(plan) {}
    bool enter() override;

private:
    void behave() override;
    Plan plan_;
};

// Flickers around the lightning
class LightningGlow final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

// The player's: he can steer it, the more the longer he has gathered it
class SteeredLightning final : public Shot {
public:
    struct Plan {
        Body::Pair from;
        Body::Pair speed;
        int charge;
        int strike;
    };
    SteeredLightning(Surroundings& around, ThingState& who, const Plan& plan) : Shot(around, who), plan_(plan) {}
    bool enter() override;

private:
    void behave() override;
    void steer();
    Plan plan_;
};

}  // namespace game
