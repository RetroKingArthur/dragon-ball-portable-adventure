#pragma once
// The computer as an opponent: in each situation it takes one of three moves by chance; after a blow it plays a row of orders.
#include "Engine/Core/Maths/Random.hpp"
#include "Game/Fight/Fighters/Fighter.hpp"
#include "Game/Fight/Pilots/ComputerKnowledge.hpp"
#include "Game/Fight/Fight.hpp"

#include <array>
#include <functional>

namespace game {

class ComputerPilot final : public Screen {
public:
    using Two = TwoFighters;
    // `can_do_great_attack`: whether its fighter has one that would begin now
    ComputerPilot(const FightData& data, engine::Random& random, const FightMoment& moment, Two& two, int side, int style, std::function<bool()> can_do_great_attack);
    bool step(const Input& input) override;

private:
    // What the choice of a move depends on. The first nine: who is in the air, and how far they are from each other.
    enum Situation : std::uint8_t { free = 0, other_storms = 9, comes_to = 10, other_comes_to = 11, other_charges = 12, other_fires = 13, other_does_great_attack = 14 };
    using Act = ComputerKnowledge::Act;
    using Move = ComputerKnowledge::Move;

    void step_move();
    void step_row();
    void begin_row(int row);
    bool answer_blow();
    void measure();
    void choose_move();
    void take(int situation, int row);
    int strength() const;

    void act(const Move& move);
    void keep_distance(int far, int near);
    void run_and_strike(int near, int pause);
    void strike_now_and_then(int pause);
    void jump_and_strike(int steps, int pause);
    void strike_after_strike();
    void charge_wave(int level);
    void rush_now_and_then(int near, int pause);
    void guard(int after, int chance);
    void answer(int after, int chance);
    void great_attack(int after);
    void climb_walls(int chance_up, int height);
    void climb_in_air(int chance_up, int height);
    void hover_and_charge(int level, int height);
    void hover(int level);
    void end_move_soon() { time_ = static_cast<std::int16_t>(move_.steps - 1); }
    std::uint32_t to_near_edge_of_view() const;
    bool is_close() const;

    const FightData& data_;
    engine::Random& random_;
    const FightMoment& moment_;
    Two& two_;
    Fighter& me_;
    const Fighter& other_;
    const ComputerKnowledge::Style& style_;
    std::function<bool()> can_do_great_attack_;

    int distance_x_ = 0;  // between the two shapes
    int distance_y_ = 0;
    int to_edge_ = 0;  // of the stage, the nearer one
    int situation_ = free;
    Move move_;
    // They run over as in the original
    std::int16_t time_ = 0;   // in this move, or since the last order of the row
    std::int8_t wait_ = 0;    // the acts count with these two
    std::int16_t count_ = 0;
    int walk_ = 0;
    bool plays_row_ = false;
    int row_ = 0;
    std::size_t next_ = 0;    // in the row
    std::uint32_t held_ = 0;  // directions that stay until the row lets them go
};

}  // namespace game
