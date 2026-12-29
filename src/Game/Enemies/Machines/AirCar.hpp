#pragma once
// Flies and shoots two bullets at a time, or drops bombs. It can come in from any side of the screen.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class AirCar final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    enum Variant : int { stays = 0, looks_ahead = 1, passes_by = 2, comes_near = 3, stays_near = 4, one_bomb = 5, many_bombs = 6 };
    enum Step : int { flies = 0, climbs = 2, has_climbed = 3, sinks = 5, has_sunk = 6, shoots = 7, breaks = 10 };
    static constexpr std::uint32_t shoots_while_coming = 0x100;  // of the flags of its place

    // The side that it comes from
    struct Entry {
        int x = 0;  // -1 left, 1 right
        int y = 0;  // -1 above, 1 below
    };
    int side() const { return place().extra[3]; }
    Entry entry() const;
    // Which way it went when it came
    bool came_to_the_left() { return it().more().own_29; }

    void recover() override { (this->*recovers_)(); }
    void begin_as_its_kind();
    void choose_what_follows();
    void choose();
    void choose_near();
    void begin_in_air(void (AirCar::*what)());
    void drift();
    void shoot_twice();

    void begin_to_wait();
    void wait();
    void take_place_beside_screen();
    void begin_to_come();
    void come();
    bool has_arrived();
    void begin_to_leave();
    void leave_screen();
    void begin_to_climb(int far);  // down if it is less than 0
    void climb();
    void begin_to_move(int far);  // back if it is less than 0
    void move_on();
    void begin_to_shoot();
    void shoot();
    void begin_bomb_run();
    void run_and_bomb();
    void begin_to_break();
    void break_up();

    void (AirCar::*recovers_)() = &AirCar::begin_to_wait;
};

}  // namespace game
