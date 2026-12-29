#pragma once
// What can be fought. A hit shakes it, pushes it back or flings it away; it falls, lies there and gets up again, may guard, be held or be dizzy.
#include "Game/Things/PlacedThing.hpp"
#include "Game/Things/Blow.hpp"

#include <initializer_list>
#include <vector>

namespace game {

class Enemy : public PlacedThing {
public:
    // What it does after a hit, instead of what its kind does
    enum class Reaction : std::uint8_t { none, shaken, pushed, flung, lands, lies, dizzy, doomed, held };

    using PlacedThing::PlacedThing;
    void hit_by(ThingState& other) override;
    // Somebody has caught it. `times`: the steps until each of his hits; the last one is negative, and lets it go, -1 with a hit.
    virtual void hold(ThingState& by, std::vector<int> times);

    virtual Reaction reaction() const { return does(&Enemy::react) ? reaction_ : Reaction::none; }

    // The parts of a hit
    void take_health(ThingState& other);
    void drop_something();
    void become_dizzy();
    void be_doomed();
    void be_pushed();
    bool be_flung();  // false if it does something else
    void land();
    void lie_down();
    void go_on(Reaction reaction);

protected:
    // It has found its feet again and goes on as its kind does
    virtual void recover() {}
    virtual bool can_recover() const { return true; }
    // The hit may meet a guard: then `flags.guards` is set
    virtual void guard() {}
    virtual bool can_guard() const { return false; }
    virtual void drop_weapon() {}
    virtual void react_with(Reaction reaction, std::optional<int> step);
    virtual int next_time_held();

    bool reels() const override;

    // What many kinds do in the same way
    struct Appearance {
        const char* name;  // of its looks, and of its figures in different colours
        int tiles;
        Area box;
        int first_hit_step;
    };
    bool appear(const Appearance& how);
    // Some cannot be held for a while when they come
    void be_safe_at_first() {
        if ((place().flags & 0x100) != 0) it().safe_time = 120;
    }
    bool stands() { return it().contact.ground; }
    void go(int speed) { it().speed.x = static_cast<std::int16_t>(it().ahead(speed)); }  // the way it looks
    // The other way
    void turn_round();
    void keep_in_limits();  // of where it may go
    void go_faster(int by, int fastest);
    void slow_down(int by);
    void go_faster_down(int by, int fastest);  // or up, if `by` is below 0
    // Turned to where it stood first
    void look_home() { it().flags.looks_left = it().place.x >> 8 >= place().x; }
    // In the air, whatever is in its way
    void float_freely();
    void fly_towards(int angle, int speed);  // see engine::full_turn
    // Up and down. `slowly`: the steps for each height are two to this power
    void hover(int slowly = 3, int high = 2) { it().speed.y = static_cast<std::int16_t>(around_.data().hovering(it().own_time++ >> slowly) * high); }
    void sink_slower(int by) { it().speed.y = static_cast<std::int16_t>(slowed(it().speed.y, by)); }
    void set_weight(int gravity, int fastest_fall) {
        it().gravity = static_cast<std::int16_t>(gravity);
        it().fastest_fall = static_cast<std::int16_t>(fastest_fall);
    }
    void weigh_as_usual() { set_weight(40, 0x300); }
    // It walks this far to one side of its place, or with 0 in its area. At the ends it looks back; false if it is between them.
    bool turns_at_ends(int way);
    void flash_somewhere();  // on it, with a sound, when a machine breaks
    void ends_strike_once_it_hit() {
        if (it().flags.has_struck) stop_striking();
    }
    void stop_striking() { it().does[ThingState::strike_box] = 0; }
    bool ended() { return it().flags.ended; }
    bool sees_opponent(int ahead, int down, int width, int height) { return opponent().body().is_in_front_of(it().body(), ahead, down, width, height); }
    int distance_x();
    bool is_beside_screen() { return it().sprite.x < 0 || it().sprite.x > 240; }
    // Which of them has the number, if each has so many: -1 for none
    static int pick(int number, std::initializer_list<int> shares);

private:
    static constexpr int longest_stun = 0x400;

    void react() { go_on(reaction_); }
    void turn_to(const ThingState& other);
    bool guards_against(ThingState& other);
    void add_stun(int more);
    void be_pushed_at_least();
    void be_moved_by(const Blow& blow);
    void be_stunned_by(const Blow& blow);
    void prepare_fall(const Blow& blow);
    int damage_of(const Blow& blow);
    void be_beaten(const Blow& blow, Body::Pair where);
    void only_hurt(const Blow& blow, Body::Pair where);
    void count_for_player(const Blow& blow, int health_before);
    void drop_by_chance();
    void drop_energy();
    void drop_better_one();
    void drop(PlacedKind kind, int variant = 0);

    void fall_as_usual();
    void end_walls_ahead();
    void machine_stands_still() {
        if (it().more().is_machine) it().step = it().first_hit_step;
    }
    void machine_shakes() {
        if (it().more().is_machine) it().shake_time = 8;
    }
    void be_itself();  // for hits, as before
    void remember_hits();
    void calm_down();
    void cannot_be_hit();
    void end_as_its_kind_does();
    void end_or_vanish();

    void be_shaken();
    void slide();
    void fly();
    void find_its_height();
    void jump_up_again();
    void bounce_from_ground();
    void bounce_from_wall();
    void end_landing();
    void lie();
    void lie_beaten();
    void vanish_in_smoke();
    void explode_while_lying();
    void get_up();
    void begin_to_stand_still();
    void tremble();
    void stagger();
    void wait_for_doom();
    void be_held();
    void let_go(ThingState& by);

    Reaction reaction_ = Reaction::none;
    std::vector<int> times_held_;
    std::size_t next_time_ = 0;
};

// Goes with an enemy that flies through the air, and hits others with it
class FlungBody final : public Helper {
public:
    using Helper::Helper;
    bool enter() override;

private:
    void behave() override;
};

}  // namespace game
