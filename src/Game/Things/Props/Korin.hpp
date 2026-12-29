#pragma once
// Korin, who does not want to be caught: he hops, runs and vanishes, and shows shadows of himself.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class Korin final : public PlacedThing {
public:
    // The small game reads them and sets some
    enum Note : std::uint32_t {
        waits_for_start = 0x1,
        is_caught = 0x2,
        was_caught_now = 0x4,
        vanishes_soon = 0x8,  // after he was caught
        has_to_stop = 0x40,
        has_stopped = 0x80,
        is_see_through = 0x200,
        may_vanish = 0x400,
        has_just_come = 0x800,
    };
    static constexpr int tiles = 42;
    static constexpr int looks = 3;  // when he flies

    using PlacedThing::PlacedThing;
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    using Does = KorinHabits::Does;
    enum Look : int { sits = 0, jumps = 2, first_flight = 3, runs_on = 4, runs_back = 5, is_hurt = 6 };

    bool has(Note note) { return (it().more_flags & note) != 0; }
    void set(Note note, bool on = true) { it().more_flags = on ? it().more_flags | note : it().more_flags & ~note; }
    const KorinHabits& habits() const { return around_.data().korin(); }
    // Of his strength
    int number(const std::vector<int>& numbers) { return numbers.at(it().level); }
    int number(const KorinHabits::Range& range);
    Does choose(const char* situation);
    void do_it(Does what);
    bool touches_wall() { return it().contact.wall_ahead || it().contact.wall_behind; }
    // To the place in front of the player, where he would be caught
    int distance();
    void look_away_from_player() { it().flags.looks_left = opponent().place.x > it().place.x; }

    void wait_for_begin();
    void begin_to_wait();
    void wait();
    void choose_what_follows();
    void begin_to_end();
    void end();

    void begin_to_hop();
    void hop();
    void begin_to_fall();
    void fall();
    void begin_to_run(Does how);
    void run();
    void begin_to_fly();
    void fly();

    enum class Vanishing : std::uint8_t { on_ground, in_air, after_flight };
    void begin_to_vanish(Vanishing how);
    void vanish();
    void choose_place();
    void send_shadows_flying();
    void begin_to_stay_away();
    void stay_away();
    void begin_to_appear();
    void appear();
    void be_hurt();
    void float_still();
    void begin_see_through();
    void end_see_through();
    int column_beside_player();

    Does run_ = Does::run_away;
    Vanishing vanishing_ = Vanishing::on_ground;
    bool appears_in_air_ = false;
};

// Goes away by itself. Korin counts them.
class KorinShadow final : public Helper {
public:
    struct Flight {
        int look = 0;
        Body::Pair place;
        Body::Pair speed;
    };
    // This one only stands there, on the ground or somewhere above it
    KorinShadow(Surroundings& around, PlacedState& korin, bool above_ground) : Helper(around, &korin), above_ground_(above_ground) {}
    KorinShadow(Surroundings& around, PlacedState& korin, const Flight& flight) : Helper(around, &korin), flight_(flight) {}
    bool enter() override;
    void leave() override;

private:
    void behave() override;
    void fade(int steps);

    bool above_ground_ = false;
    bool fades_ = false;
    std::optional<Flight> flight_;
};

}  // namespace game
