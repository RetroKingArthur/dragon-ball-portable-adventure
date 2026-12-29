#pragma once
// The soft giant under Muscle Tower. Nothing hurts it until the cold wind from outside freezes it. It seizes who is near and spits.
#include "Game/Screens/Screen.hpp"
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

#include <array>

namespace game {

class Buyon final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;
    void hit_by(ThingState& other) override;

    enum Step : int {
        stands_there = 0, opens_arms = 1, reaches_out = 2, seizes = 3, shakes_him = 4, lets_go = 5, breathes_in = 6, holds_breath = 7, spits = 8, rests = 9, wobbles = 10, is_frozen = 11, thaws = 12,
        first_hit = 13, melts = 15, is_gone = 16
    };

    // The wind meets it, or does not any more
    void feel_wind(bool blows);

private:
    enum Attack : int { spits_once = 0, spits_quickly = 1, spits_downwards = 2, spits_upwards = 3 };

    bool can_guard() const override { return false; }
    void recover() override { freezes_ ? freeze() : begin_to_wait(); }
    void choose();
    void come_in();
    void show_darker(int strength);
    void begin_to_wait();
    void wait();
    void begin_to_grab();
    void grab();
    void begin_to_attack(Attack attack);
    void attack();
    void begin_to_spit();
    void spit();
    void spit_at_him(int speed, int waits);
    void spit_quickly(int times);
    void spit_towards(int angle);
    void begin_to_rest();
    void rest();
    void wobble();
    void freeze();
    void stay_frozen() {}
    void thaw();
    void end_thawing();
    void begin_to_melt();
    void melt();

    bool freezes_ = false;
};

// What it seizes with has a picture of its own
class BuyonsArm final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

class Spittle final : public Shot {
public:
    struct Plan {
        int speed = 0;
        int angle = 0;
        bool at_him = false;  // the angle does not count then
        int waits = 0;        // steps until it is seen
    };
    Spittle(Surroundings& around, ThingState& buyon, const Plan& plan) : Shot(around, buyon), plan_(plan) {}
    bool enter() override;

private:
    void behave() override;
    Plan plan_;
};

// Two blocks of ice in the wall: once they are broken the wind comes in, and is seen as two bright stripes
class ColdWind final : public Screen {
public:
    ColdWind(Surroundings& around, Buyon& buyon, const ThingPlace& place) : around_(around), buyon_(buyon), place_(place) {}
    ~ColdWind() override;
    void begin() override;
    bool step(const Input& input) override;

private:
    struct Stripe {
        ThingName ice = ThingName::nobody;
        bool is_seen = false;
        int steps = 0;
        int length = 0;
        int half_height = 0;
        int right = 0;
        int top = 0;
        int bottom = 0;
    };
    void show_brighter();
    void forget_who_has_gone();
    bool blows_through(const Stripe& stripe);
    void blow(Stripe& stripe);
    static void place(Stripe& stripe, const ThingState& ice);
    void show_stripes();
    void hide_stripes();
    bool is_over();

    Surroundings& around_;
    Buyon& buyon_;  // only as long as it has a name
    ThingPlace place_;
    ThingName name_ = ThingName::nobody;
    std::array<Stripe, 2> stripes_{};
    int time_ = 0;
    bool has_begun_ = false;
};

}  // namespace game
