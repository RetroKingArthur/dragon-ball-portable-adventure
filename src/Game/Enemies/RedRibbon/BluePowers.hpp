#pragma once
// What the general does without touching anybody. The player can do it as well when he is the general.
#include "Game/Things/Shots.hpp"

namespace game {

// The light around him
class StrangeLight final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override { me().flags.gone |= me().flags.ended; }
};

// Makes everybody before him stand still, and the level is seen in large squares for a moment
class FreezingWave final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;
    void leave() override;

private:
    void behave() override;
};

class StrangeStone final : public Shot {
public:
    enum class Kind : std::uint8_t {
        falls = 0,
        falls_on_him = 1,     // as soon as he is below it
        flies_to_him = 2,
        comes_from_side = 3,
        huge = 4,
    };
    // `number` of those that come together; of those from the side: how much higher than their maker they come
    StrangeStone(Surroundings& around, ThingState& maker, int number, Kind kind) : Shot(around, maker), number_(number), kind_(kind) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    enum class Does : std::uint8_t { hangs, flies_across, breaks };
    enum Part : std::int16_t { comes_down = 0, waits = 1, trembles = 2, falls_down = 3, falls_through = 4 };  // of `hangs`

    void behave() override;
    void look_as_players();
    void look_as_enemys();
    int waiting_time();
    void find_place();
    bool is_held();  // by who has called it
    void fall_from_above();
    void hang();
    void let_loose();
    void go_down();
    void begin_to_fly();
    void tremble();
    void come_loose();
    void fall_huge();
    void fly_across_from_side();
    void break_up();
    ThingState* goal();

    int number_;
    Kind kind_;
    Does does_ = Does::hangs;
};

}  // namespace game
