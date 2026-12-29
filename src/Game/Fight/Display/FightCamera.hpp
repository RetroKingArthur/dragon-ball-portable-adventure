#pragma once
// The view over a fight and the stage behind it: two pictures of 512 x 512 pixels, the far one moves more slowly.
#include "Game/Fight/FightData.hpp"
#include "Game/Fight/Display/Sight.hpp"
#include "Game/Screens/Stage.hpp"

namespace game {

class FightCamera final : public Screen {
public:
    struct Place {
        int x = 0;
        int y = 0;
    };
    FightCamera(const ScreenTools& tools, const FightData& data, const FightSight& sight, int stage);

    void begin() override;
    bool step(const Input& input) override;

    void shake(int kind);
    // `steps`: how many are left. Not while the fight stands still
    void shake_for(int kind, int steps);
    Place place() const { return place_; }
    Place goal() const { return goal_; }

    static constexpr int widest = 512 - 240;
    static constexpr int lowest = 512 - 160;

private:
    void find_goal();
    void follow();
    void show() const;

    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    int stage_;
    Place place_{widest / 2, lowest};
    Place goal_ = place_;
    int shake_ = 0;
    int shake_left_ = 0;
};

}  // namespace game
