#pragma once
// Those who have a fight for themselves. They guard, get furious when they had to do so too often, and are faster once half of their health is gone.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class Boss : public Enemy {
public:
    using Enemy::Enemy;

protected:
    struct Entrance {
        const char* looks;
        Area box;
        int first_hit_step;
        int tiles;
        engine::AnimationName picture;
    };
    bool come(const Entrance& how);
    bool can_guard() const override { return true; }

    bool is_weakened() { return it().health <= around_.data().health(place().kind, around_.level().difficulty) >> 1; }
    // After too many guards: the next attack cannot be stopped, and he shows it with other colours
    bool is_furious() { return it().more().own_28; }
    void show_fury(const char* colours);
    void end_fury();
    void show_fury_if_due(const char* colours) {
        if (is_furious()) show_fury(colours);
    }
    void end_fury_if_due() {
        if (is_furious()) end_fury();
    }
    void take_own_colours();
    // Some show it from the first attack on until one has ended, and take their colours back at once
    void show_fury_once(const char* colours);
    void end_shown_fury();
    void forget_hits();

    // He holds his arms up for some steps, and strikes back when he had to do so too often
    struct Guarding {
        int step;
        int steps;
        int too_often = 3;
        bool stays_in_air = false;  // his fall is not touched by it
        bool moves = true;  // his picture
    };
    virtual Guarding guarding() const { return {}; }
    void guard() override;
    virtual bool forgets_hits() { return it().level == 0; }
    virtual void strike_back() {}
    virtual void go_on_after_guard() { recover(); }

    void stand_ready(int gravity = 50, int fastest_fall = 0x3a0) { set_weight(gravity, fastest_fall); }
    void do_not_sink() {
        if (stands()) it().speed.y = 0;
    }
    bool is_at_limit(int near);  // of where he may go, the way he looks

    // The talk before the fight. `cue`: how far it is
    int cue() { return around_.level().cue; }
    bool talk_is_over() { return around_.is_over(); }
    void begin_next_path();
    void begin_right_here(Body::Pair place);
    void strike_ground();  // smoke and pieces before him

private:
    void guard_on();
};

}  // namespace game
