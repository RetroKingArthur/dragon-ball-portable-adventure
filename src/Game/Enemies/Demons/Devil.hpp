#pragma once
// The devil in the arena of Baba: thrusts with his fork, flies, dives, throws small rays from the air, and his great ray finishes whoever is not pure of heart.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

#include <array>

namespace game {

class Devil final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int {
        stands_there = 0, walks = 1, walks_back = 2, is_about_to_hop = 3, hops = 4, has_hopped = 5, is_about_to_hop_back = 6, hops_back = 7, has_hopped_back = 8, crouches = 9, jumps = 10,
        turns_over = 11, falls = 12, lands = 13, flaps = 14, aims_fork = 15, thrusts = 16, is_about_to_dive = 17, dives = 18, rises_again = 19, hovers = 20, throws_ray = 21,
        lifts_hands = 22, gathers = 23, opens_hands = 24, sends_ray = 25, lowers_hands = 26, holds_arms_up = 27, first_hit = 28
    };
    // What a jump becomes at its highest place
    enum class Then : std::uint8_t { flies, hovers, dives, comes_down_on_him };

    void recover() override { begin_to_wait(); }
    void guard() override;
    void hold_arms_up();
    void choose();
    void choose_attack();
    void strike_back() override;
    void choose_in_the_air();

    void show_his_fury();
    void end_his_fury();
    bool flies() { return it().more().own_29; }
    bool is_below_his_place() { return is_below(32); }
    bool is_below(int pixels) { return place().y + pixels < it().place.y >> 8; }

    void begin_to_wait();
    void wait();
    void begin_to_walk(bool ahead);
    void walk();
    void begin_to_hop();
    void hop();
    void begin_to_hop_back();
    void hop_back();
    void jump_off(int speed, int up);
    void begin_to_jump(Then then);
    void jump();
    void begin_to_fall();
    void begin_to_fly();
    void fly();
    void rush();
    void keep_away();
    void flap_again(int height);
    void begin_to_hover();
    void hover_and_throw();
    void begin_to_dive();
    void choose_number_of_dives();
    void swing_back();
    void dive();
    void begin_to_thrust();
    void thrust();
    void begin_ray();
    void use_ray();
};

}  // namespace game
