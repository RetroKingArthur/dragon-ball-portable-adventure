#include "Game/Fight/StoryGoals.hpp"

namespace game {

bool GoalWatcher::step(const Input&) {
    if (!reached()) return true;
    moment_.goal_reached = true;
    return false;
}

bool GoalWatcher::reached() {
    constexpr int three = 3;
    switch (goal_) {
        case StoryGoal::none: return false;
        case StoryGoal::three_hits: return moment_.hits[0] >= three;
        case StoryGoal::three_guards:
            if (!moment_.stands_still && sight_.fighter(0).guards_blow) ++done_;
            return done_ >= three;
        case StoryGoal::hit_after_guard: return guard_and_hit();
        case StoryGoal::throw_down: return throw_and_lie();
    }
    return false;
}

bool GoalWatcher::guard_and_hit() {
    if (done_ == 0) {
        if (sight_.fighter(0).turns_blow_away) done_ = 1;
        return false;
    }
    return sight_.fighter(1).is_hit;
}

bool GoalWatcher::throw_and_lie() {
    const FighterSight other = sight_.fighter(1);
    if (done_ == 0) {
        if (other.is_thrown_up) done_ = 1;
    } else if (done_ == 1) {
        if (other.is_hit_in_air) done_ = 2;
    } else {
        return other.lies_down;
    }
    return false;
}

}  // namespace game
