#pragma once
// Pilaf's last machine: walks and strikes, has a gun and missiles, and flies out of the picture to aim at the player from above.
#include "Game/Enemies/PilafsMachines/WarMachine.hpp"

namespace game {

class BattleJacket final : public WarMachine {
public:
    using WarMachine::WarMachine;
    bool enter() override;

    // For what it shoots with
    Body::Pair mark() const { return mark_; }
    bool shows_mark() const { return current_step() == aims || has_fixed_mark(); }
    bool has_fixed_mark() const { return current_step() == is_sure; }
    bool is_strong_one() { return it().level != 0; }
    void be_hit_by_own(ThingState& missile);

private:
    enum Step : int {
        stands_there = 0, walks = 1, draws_back = 3, punches = 4, has_punched = 5, lifts_gun = 6, fires = 7, lowers_gun = 8, opens = 9, sends_missiles = 10, closes = 11, crouches = 12, rises = 13,
        falls = 14, has_landed = 15, flies = 16, aims = 17, is_sure = 18, sends_small_one = 19, stops_aiming = 20, loads = 21, sends_big_one = 22, has_sent = 23, first_hit = 24, is_hit_from_above = 26,
        breaks = 27, is_broken = 28
    };
    // How it moves while it is in the air
    enum JumpKind : int { straight = 0, near = 1, away = 2, over_him = 3 };

    int current_step() const { return static_cast<const PlacedState&>(state()).step; }
    const char* colours_of_fury() const override { return "battle-jacket"; }
    void recover() override { begin_to_wait(); }
    void guard() override;
    bool is_strong() override { return is_weakened() || it().level != 0; }
    void choose();
    void choose_attack();
    void begin_attack(void (BattleJacket::*what)(), Step step);
    void end_attack();
    Body::Pair place_near();

    void begin_to_wait();
    void wait();
    void begin_to_walk(int times);  // below 0: back
    void walk();
    void stir_ground_below(int step) { stir_ground(step, feet); }
    void begin_to_punch();
    void punch();
    void begin_to_shoot();
    void shoot();
    void send_bullet();
    void begin_missiles();
    void use_missiles();
    void send_missiles();
    void begin_to_jump(JumpKind kind);
    void begin_to_fall();
    void jump();
    void steer_in_air();
    void land(int sound);

    void begin_to_fly_up();
    void fly_up();
    void begin_to_float();
    void float_above();
    void go_to_column(int left, int right);
    void begin_to_aim();
    void aim();
    void move_mark();
    void send_small_missile();
    void begin_big_missile();
    void use_big_missile();
    void begin_to_come_down();
    void come_down();

    void begin_breaking();
    void break_apart();
    void begin_to_explode();
    void explode();

    static constexpr int feet = 28;  // below its middle
    Body::Pair mark_;
    Body::Pair mark_speed_;
};

}  // namespace game
