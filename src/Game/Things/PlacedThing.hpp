#pragma once
// What stands in a level, or comes while it runs: enemies, items, doors. It counts the hits it gets, may guard, and is shaken by them.
#include "Game/Things/PlacedState.hpp"
#include "Game/Things/Thing.hpp"

#include <optional>
#include <utility>

namespace game {

// The kinds of things, as the list of a level has them
enum class PlacedKind : std::uint16_t {
    pterosaur = 0,
    bandit = 1,
    bandit_2 = 2,
    soldier = 3,
    soldier_2 = 4,
    wolf = 5,
    robot = 6,
    air_car = 7,
    drone = 8,
    unused_9 = 9,
    imp = 10,
    metal_man = 11,
    bat = 12,
    demon = 13,
    giran = 14,
    first_boss = 50,
    bear_thief = 50,
    yamcha = 51,
    ninja = 52,
    metal_boss = 53,
    buyon = 54,
    pirate_robot = 55,
    blue = 56,
    round_robot = 57,
    walker_robot = 58,
    great_robot = 59,
    krillin = 60,
    giant_missile = 61,
    devil = 62,
    battle_jacket = 63,
    winged_demon = 64,
    big_demon = 65,
    goku = 66,
    yamcha_again = 68,
    krillin_again = 69,
    last_boss = 99,
    energy_1 = 100,
    energy_2 = 101,
    energy_3 = 102,
    energy_4 = 103,
    invincible = 104,
    charge = 105,
    life = 106,
    more_health = 107,
    more_strength = 108,
    more_energy = 109,
    new_thing = 110,  // for the collection
    collected = 111,
    time = 112,
    points = 113,
    exit = 150,
    enemy_maker = 151,
    arena = 152,
    entrance = 153,
    iron_ball = 154,
    spy_camera = 155,
    korin = 156,
    breakable_tile = 157,
    ice_block = 158,
    front_layer = 159,
    ribbon_stone = 160,
    hit_area = 161,
    moving_limits = 162,
    turtle = 163,
    roshi = 164,
    pole_hint = 165,
    spikes = 166,
    endless_level = 167,
    wavy_layer = 168,
    pilaf = 169,
    shu = 170,
    mai = 171,
    old_man = 172,
    platform = 173,
    tien = 174,
    piccolo = 175,
    cloud_rider = 176,
    puar = 177,
    boulder = 178,
    stone = 179,
    wave_maker = 180,
    bulma = 181,
    oolong = 182,
    go_sign = 183,
};

class PlacedThing : public Thing {
public:
    PlacedThing(Surroundings& around, ThingPlace place) : Thing(around), place_(std::move(place)) {}

    bool step(const Input& input) override;
    void leave() override;

    // The common part of the beginning
    static void set_up(PlacedState& thing, const ThingPlace& place, Surroundings& around);
    static void clear(PlacedState& state);
    // A new behaviour: `step` of it has a look, none: it stays as it is
    static void change(PlacedState& state, std::optional<int> step);
    // One of those that a fight waits for, if it is beaten
    static void count_beaten(PlacedState& state, const ThingPlace& place, Surroundings& around);

protected:
    PlacedState& it() { return static_cast<PlacedState&>(me()); }
    const ThingPlace& place() const { return place_; }
    bool is(PlacedKind kind) const { return place_.kind == static_cast<int>(kind); }

    void set_up() { set_up(it(), place_, around_); }
    void change(std::optional<int> step) { change(it(), step); }
    // What it does from now on in each step
    template <class Kind>
    void start(void (Kind::*what)(), std::optional<int> step) {
        doing_ = static_cast<Doing>(what);
        change(step);
    }
    void behave() override { (this->*doing_)(); }
    template <class Kind>
    bool does(void (Kind::*what)()) const {
        return doing_ == static_cast<Doing>(what);
    }
    // Whether it was hit and has not yet found its feet again
    virtual bool reels() const { return false; }
    // Each of its steps has one of these
    void use_looks(const char* name) { looks_ = &around_.data().looks(name); }
    virtual std::optional<engine::AnimationName> look() { return looks_ == nullptr ? std::nullopt : std::optional(looks_->at(it().step)); }

    bool is_far() override;
    PlayerState& player() { return around_.player(); }
    void look_at_player() { me().look_at(opponent()); }
    ThingState& opponent();

    // Goes on by itself. True when the way has come to its end, or begins again.
    bool follow(const Path& path);

    // The number for its strength
    int by_level(int first, int second, int third, int fourth) { return it().level == 0 ? first : it().level == 1 ? second : it().level == 2 ? third : fourth; }

private:
    using Doing = void (PlacedThing::*)();
    void do_nothing() {}
    void count_times_down();
    void shake_after_hit();
    void go_on_unless_stopped();
    static constexpr int metal_palette = 3;  // of machines while they are shaken

    Doing doing_ = &PlacedThing::do_nothing;
    ThingPlace place_;
    const Looks* looks_ = nullptr;
};

}  // namespace game
