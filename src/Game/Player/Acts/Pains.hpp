#pragma once
#include "Game/Player/Player.hpp"

#include <vector>

namespace game {

struct Blow;

// What others do to him: he is hit, flung away, burns, freezes, is dizzy, or somebody holds him. Without health the level ends here.
class PlayerPains final : public PlayerPart {
public:
    using PlayerPart::PlayerPart;
    void begin(Act act) override;
    void step(Act act) override;

    void be_hit_by(ThingState& other);
    // `times`: the steps until each of his pains; the last one is negative, and lets him go. False if he cannot be held now.
    bool hold(const ThingState& grip, std::vector<int> times);

private:
    // How far he is while he is flung away; `count` keeps it
    enum Flung : std::int16_t { lost, rises, comes_down, bumps, bounces, lies, gets_up };

    void take_health(ThingState& other);
    int damage_of(const Blow& blow);
    void cry(const Blow& blow);
    void add_stun(const Blow& blow);
    void look_away_from(const ThingState& other);
    // False if it did not do more than to hurt him
    bool be_pushed_by(const Blow& blow);

    void begin_flight();
    void begin_defeat();
    void begin_burning();
    void begin_freezing();
    void begin_dizziness();
    void begin_doom();

    void reel();
    void fly();
    bool finds_his_feet_in_time();
    void wait_for_slow_fall();
    void fall();
    void bump(int look);
    void leave_bump();
    void bounce();
    void lie();
    void lose();
    void get_up();
    void burn();
    void freeze();
    void stagger();
    void wait_for_doom();
    void be_held();
    void let_go(Body::Pair push);

    // He lands on his feet again, before he has fallen
    void recover();
    bool presses_something() { return me().health > 0 && (me().pressed & (key::jump | key::strike | key::directions)) != 0; }
    bool is_out_of_sight();
    void stop_charging();
    void fall_again();
    void shake_machine();
    void tremble();
    void be_well();

    std::vector<int> times_;  // see `hold`
    std::size_t next_time_ = 0;
};

}  // namespace game
