#pragma once
// The large one from the tournament, who comes with the small fry: runs, jumps and strikes up to three times in a row.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Giran final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Step : int {
        waits = 0, walks = 3, runs = 4, crouches = 7, jumps = 8, rises = 9, comes_down = 10, has_landed = 11, first_strike = 15, second_strike = 16, third_strike = 17,
        kicks = 18, kicks_down = 19, hops = 57, has_hopped = 58, hops_back = 59, has_hopped_back = 60
    };
    enum class Jump : std::uint8_t { onto_him, away };

    void recover() override { begin_to_wait(); }
    void choose();
    void choose_near();
    void begin_to(void (Giran::*what)(), Step step);
    void end_attack();

    void begin_to_wait();
    void wait();
    void begin_to_walk();
    void begin_to_run();
    void run();
    void count_steps();
    void begin_to_hop();
    void begin_to_hop_back();
    void jump_back(int speed);
    void hop_off();
    void hop();
    void begin_to_jump(Jump kind);
    void jump_off();
    void jump();
    void steer();
    bool begin_to_kick();
    void begin_to_fall();
    void kick();
    void begin_to_kick_down();
    void kick_down();
    void fling_with(int x, int y);
    void begin_combo();
    void do_combo();
};

}  // namespace game
