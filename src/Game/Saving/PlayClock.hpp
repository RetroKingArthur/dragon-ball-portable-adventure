#pragma once
// Counts how long a saved game was played in all, in the menus and scenes too.
#include "Game/Screens/Stage.hpp"

namespace game {

class PlayClock final : public Screen {
public:
    explicit PlayClock(const ScreenTools& tools) : tools_(tools) {}
    // Whoever ends everything begins with an empty screen
    ~PlayClock() override {
        tools_.display.begin_with_sprites(true);
        tools_.display.clear();
    }
    bool step(const Input&) override {
        Save& save = tools_.saves.now();
        if (save.clock_runs != 0) ++save.play_time;
        return true;
    }

private:
    const ScreenTools& tools_;
};

}  // namespace game
