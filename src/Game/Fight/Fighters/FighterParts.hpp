#pragma once
// The groups of behaviours that every fighter has.
#include "Game/Fight/Fighters/FighterMoves.hpp"

namespace game {

// Standing, walking, dashing, guarding, posing
class GroundMoves final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    void start_stand(Fighter& me);
    void start_dash(Fighter& me, bool forward);
    void start_brake(Fighter& me);
    void start_guard(Fighter& me);
    bool obey(Fighter& me);  // dashes, jumps and blows
    void go_back(Fighter& me);
    void step_stand(Fighter& me);
    void charge(Fighter& me);
    void step_walk_forward(Fighter& me);
    void step_walk_back(Fighter& me);
    void step_dash_forward(Fighter& me);
    void step_dash_back(Fighter& me);
    void step_brake(Fighter& me);
    void step_guard(Fighter& me);
    void guard(Fighter& me);
    void step_pose(Fighter& me);
};

// Jumps, the wall at the edge of the picture, hovering
class AirMoves final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    struct Jump {
        int state = 0;
        int variant = 0;
        FighterSheet::Way way = FighterSheet::jump;
        int sound = 0;
        int effect = 0;
    };
    void start_jump(Fighter& me, const Jump& jump, int direction);
    void start_after_crouch(Fighter& me, int what);
    void start_fall(Fighter& me);
    void start_jump_again(Fighter& me);
    void start_cling(Fighter& me);
    enum class From : std::uint8_t { up, ahead, down };
    void start_leave_wall(Fighter& me, From from);
    void start_hover(Fighter& me);
    void step_crouch(Fighter& me);
    void step_crouch_low(Fighter& me);
    void step_jump(Fighter& me);
    bool act_in_air(Fighter& me);
    void rise(Fighter& me);
    void step_jump_again(Fighter& me);
    void step_cling(Fighter& me);
    void step_leave_wall(Fighter& me);
    void step_hover(Fighter& me);
    void steer_hovering(Fighter& me);
};

// Struck, thrown about, lying, getting up
class StruckMoves final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    void start_struck(Fighter& me);
    void start_struck_in_air(Fighter& me);
    void start_crumple(Fighter& me);
    void start_fly_up(Fighter& me);
    void start_fly_away(Fighter& me);
    void start_slammed(Fighter& me);
    void start_hit_wall(Fighter& me);
    void start_lie(Fighter& me);
    void start_drop_from_wall(Fighter& me);
    void start_come_to(Fighter& me);
    void start_get_up(Fighter& me);
    void start_beaten(Fighter& me);
    void step_struck(Fighter& me);
    void step_struck_in_air(Fighter& me);
    void step_fly_up(Fighter& me);
    void step_fly_away(Fighter& me);
    void step_slammed(Fighter& me);
    void step_come_to(Fighter& me);
    void step_lie_beaten(Fighter& me);
    void step_get_up(Fighter& me);
    void begin_next_at_end(Fighter& me, int what);
    void drop(Fighter& me);  // onto the floor, with dust and a shake
    void cry(const Fighter& me) const;
};

// Rows of blows on the ground and in the air, and what ends them
class Blows final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    static int choose_row(const Fighter& me, const FighterSheet::Blows& blows);  // -1: none
    void begin_blow(Fighter& me, int state, const FighterSheet::Blows& blows, int row);
    void start_strike(Fighter& me);
    void start_strike_in_air(Fighter& me);
    void start_hold_out(Fighter& me);
    void start_hold_out_in_air(Fighter& me);
    void swing(const Fighter& me) const;
    void cry(const Fighter& me, const FighterSheet::Blows& blows, int row) const;  // another one for the last blow of a row
    void step_strike(Fighter& me);
    void recoil(Fighter& me);
    void step_strike_in_air(Fighter& me);
    void step_fail(Fighter& me);
    void step_fail_in_air(Fighter& me);
    void step_hold_out(Fighter& me);
    void step_hold_out_in_air(Fighter& me);
    void step_end_blow(Fighter& me);
    void step_end_blow_in_air(Fighter& me);
    void step_appear_behind(Fighter& me);
    void end_on_ground(Fighter& me);
    void fall_on(Fighter& me);
    void strike_again(Fighter& me, int what);
    static void remember(Fighter& me);
};

// A blow out of a dash, and vanishing to the other side
class StormMoves final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    void start_storm(Fighter& me);
    void start_end(Fighter& me);
    void start_vanish(Fighter& me);
    void step_storm(Fighter& me);
    bool react(Fighter& me);
    void follow(Fighter& me);
    void step_end(Fighter& me);
    void step_vanish(Fighter& me);
};

// In the hands of the other one, during his great attack
class GrippedMoves final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    void start_gripped(Fighter& me);
    void start_dashed_down(Fighter& me);
    void start_held(Fighter& me);
    void step_gripped(Fighter& me);
    void step_dashed_down(Fighter& me);
    void step_held(Fighter& me);
    void step_drained(Fighter& me);
    void step_caught(Fighter& me);
    void lie_still(Fighter& me);
    void animate_anew(Fighter& me) const;
    void show_glow(const Fighter& me) const;
    static void show_behind(Fighter& me);
};

// A wave of energy: aims, fires, ends
class WaveMoves final : public FighterPart {
public:
    using FighterPart::FighterPart;
    bool start(Fighter& me, int what) override;
    bool step(Fighter& me) override;

private:
    enum Part : std::uint8_t { aims, fires, ends };
    void start_wave(Fighter& me);
    void start_fire(Fighter& me);
    void show_glow(const Fighter& me) const;
    void step_aim(Fighter& me);
    void step_fire(Fighter& me);
    void leave(Fighter& me);
};

}  // namespace game
