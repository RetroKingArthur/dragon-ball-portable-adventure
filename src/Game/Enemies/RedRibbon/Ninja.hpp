#pragma once
// Murasaki, the Ninja: throws stars and knives, vanishes, and comes down from above. Later there are five of him, see NinjaGroup.
#include "Game/Enemies/Boss.hpp"
#include "Game/Enemies/RedRibbon/NinjaWeapons.hpp"

namespace game {

class Ninja final : public Boss {
public:
    using Boss::Boss;
    bool enter() override;
    static void let_attack(PlacedState& ninja) { ninja.more().own_29 = true; }  // of a group: only then they do
    static bool hides(const PlacedState& ninja) { return ninja.step == is_hidden; }

private:
    enum Step : int {
        stands_there = 0, hops = 1, lands = 2, hops_back = 3, lands_behind = 4, vanishes = 5, gets_ready = 6, holds_weapon = 7, throws = 8, floats = 9,
        throws_from_air = 10, falls_down = 11, comes_from_above = 12, dives = 13, ends_dive = 14, is_hidden = 15, guards = 16
    };
    enum class Weapon : std::uint8_t { knives, stars, returning };
    enum class Comes : std::uint8_t { above, throwing, hidden };  // when he has vanished

    void recover() override { begin_to_wait(); }
    void guard() override;
    Guarding guarding() const override { return {.step = guards, .steps = 12, .too_often = 2}; }
    bool forgets_hits() override { return it().level == 0 || is_one_of_group(); }
    void strike_back() override { chance(2) != 0 ? begin_to_vanish(Comes::above) : begin_to_vanish(Comes::throwing); }
    void drop_weapon() override { around_.make(std::make_unique<WoodInstead>(around_, it())); }

    bool is_one_of_group() { return it().variant != 0; }
    bool is_strong_one() { return !is_one_of_group() && it().level != 0; }
    void start_still(void (Ninja::*what)(), Step step);
    void show_again() { it().flags.hidden = it().flags.no_hits = false; }
    void be_gone() { it().flags.hidden = it().flags.no_hits = true; }
    void take_place(int x, int other_side, bool is_outside_there);
    void throw_blade(ThrownBlade::Kind kind, Body::Pair from) { around_.make(std::make_unique<ThrownBlade>(around_, it(), kind, from)); }

    void begin_intro();
    void come_in();
    int place_in_group();
    void choose();
    void begin_to_wait();
    void wait();
    void begin_to_hop();
    void begin_to_hop_back();
    void hop();
    void begin_to_vanish(Comes how);
    void vanish();
    void begin_to_hide();
    void hide();
    void begin_to_throw(Weapon weapon);
    void throw_weapon();
    void end_throw();

    // From the air. The strong one does it up to three times in a row
    void begin_from_above();
    void begin_from_air();
    int times_again();
    void go_above_player();
    void go_beside_player();
    void attack_from_air();
    void attack_again_from_air();
    void throw_while_floating();
    void end_in_air();

    Weapon weapon_ = Weapon::knives;
    Comes comes_ = Comes::above;
    bool changes_attacks_ = false;
};

// The five. Only one or two of them attack at a time.
class NinjaGroup final : public Thing {
public:
    NinjaGroup(Surroundings& around, const ThingPlace& place) : Thing(around), place_(place) {}
    bool enter() override;
    bool step(const Input& input) override;
    void leave() override;

private:
    void behave() override {}
    void let_some_attack();

    ThingPlace place_;
    std::vector<PlacedState*> all_;
    int time_ = 60;
};

}  // namespace game
