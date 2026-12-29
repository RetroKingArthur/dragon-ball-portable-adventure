#pragma once
// Select in a level: the screen turns white, the level is put aside, and what was found opens. Afterwards the level goes on as if nothing had happened.
#include "Game/Menus/InLevel/LevelPause.hpp"
#include "Game/Screens/Stage.hpp"

namespace game {

class CollectionVisit final : public Screen {
public:
    CollectionVisit(const ScreenTools& tools, LevelPause& level) : tools_(tools), level_(level) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    void open();

    const ScreenTools& tools_;
    LevelPause& level_;
    engine::ScreenFade* fade_ = nullptr;
    int steps_ = 0;
};

}  // namespace game
