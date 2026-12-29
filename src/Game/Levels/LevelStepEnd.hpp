#pragma once
// The end of each step of a level, after everything in it has moved: who has hit whom, the clock, and Start.
#include "Game/Things/Surroundings.hpp"

#include <functional>

namespace game {

class LevelStepEnd final : public Screen {
public:
    // What others do in it
    struct Parts {
        std::function<void()> settle_hits;  // they work, and are forgotten
        std::function<void()> draw;         // the level, while the picture of the next step is prepared
        std::function<bool()> can_pause;
        std::function<bool()> pause_is_wanted;  // without Start
        std::function<void()> pause;
        std::function<void()> end;
    };
    LevelStepEnd(Surroundings& around, Parts parts) : around_(around), parts_(std::move(parts)) {}
    ~LevelStepEnd() override { parts_.end(); }

    bool step(const Input& input) override;

private:
    void turn_flags();
    void run_clock();

    Surroundings& around_;
    Parts parts_;
};

}  // namespace game
