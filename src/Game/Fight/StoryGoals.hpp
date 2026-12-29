#pragma once
// Fights in which the story waits for something else than the end.
#include "Game/Fight/Fight.hpp"

namespace game {

class GoalWatcher final : public Screen {
public:
    GoalWatcher(StoryGoal goal, const FightSight& sight, FightMoment& moment) : goal_(goal), sight_(sight), moment_(moment) {}
    bool step(const Input& input) override;
    StoryGoal goal() const { return goal_; }

private:
    bool reached();
    // One after the other
    bool guard_and_hit();
    bool throw_and_lie();

    StoryGoal goal_;
    const FightSight& sight_;
    FightMoment& moment_;
    int done_ = 0;
};

}  // namespace game
