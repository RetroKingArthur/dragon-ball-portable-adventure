#pragma once
// The name of a fighter on a plate that comes in from his side before the fight. The name appears on it when the picture flashes.
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Versus/Contestant.hpp"

namespace game {

class VersusName final : public Screen {
public:
    VersusName(const ScreenTools& tools, const FighterLook& look, Side side, const bool& name_is_seen, std::uint32_t tiles);

    bool step(const Input& input) override;

private:
    void move();

    MenuSprites sprites_;
    Side side_;
    const bool& name_is_seen_;
    engine::Sprite name_;
    engine::Sprite plate_;
    bool is_ready_ = false;
    int x_;
};

}  // namespace game
