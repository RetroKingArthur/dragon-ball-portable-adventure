#pragma once
// The missile of the air fight, with somebody in it. It hovers at the right place of the picture, rams the player, and shoots with a ray once it is half broken.
#include "Game/Enemies/Boss.hpp"
#include "Game/Things/Shots.hpp"

namespace game {

class GiantMissile final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;

private:
    enum Step : int {
        hovers = 0, rams = 1, is_ready_to_ram = 2,
        // Without its hull
        hovers_open = 3, turns_to_shoot = 4, looks_for_place = 5, gathers = 6, begins_ray = 7, sends_ray = 8, ends_ray = 9, turns_to_charge = 10, aims = 11, waits_for_charge = 12, charges = 13,
        ends_charge = 14, loses_hull = 16, breaks_open = 26, falls_down = 27, is_gone = 28
    };
    static constexpr int first_hit = 16;
    static constexpr int first_hit_when_open = 24;

    bool is_open() { return it().more().own_29; }
    void recover() override { is_open() ? begin_to_return() : begin_to_wait(); }
    void guard() override;
    void take_up(void (GiantMissile::*what)(), Step step);
    void show_anger() { show_fury_if_due("giant-missile-1"); }
    void choose();
    void choose_attack();
    void go_on_after_attack();

    // Until it is between these places on the screen
    struct Pace {
        int faster;
        int fastest;
        int slower;
    };
    void go_to_column(int left, int right, Pace pace);
    void go_to_height(int top, int bottom, Pace pace);
    // Nearer to the opponent. False: it was already there in this direction
    bool go_to_column_of(int from, int near_enough, Pace pace);
    bool go_to_height_of(int near_enough, Pace pace);
    bool goes_to_middle();  // to lose its hull there

    void come_in();
    void begin_to_wait();
    void wait();
    void begin_to_wander();
    void wander();
    void begin_to_change_height(int way);  // below 0: up, 2 is further than 1
    void change_height();
    void begin_to_rush();
    void rush();
    void begin_to_ram();
    void ram();
    void begin_to_lose_hull();
    void lose_hull();
    bool bursts();

    void begin_to_return();
    void return_to_place();
    void begin_to_charge();
    void charge();
    void aim_charge();
    void fly_across();
    void begin_ray();
    void use_ray();
    void look_for_place();
    void gather();
    void send_ray();
    void begin_breaking();
    void break_apart();
};

}  // namespace game
