#pragma once
// How much health a fighter starts with: one to four marks, on his side of the screen. It is seen while that is chosen.
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Versus/Contestant.hpp"

namespace game {

class HealthPanel final : public Screen {
public:
    static constexpr int most = 4;

    HealthPanel(const ScreenTools& tools, Side side, const Contestant& contestant, std::uint32_t tiles)
        : sprites_(tools, tiles), layout_(tools.assets, "health"), left_(side == Side::left ? 0 : 152), contestant_(contestant) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    void draw();

    MenuSprites sprites_;
    MenuLayout layout_;
    int left_;
    const Contestant& contestant_;
    bool is_ready_ = false;
    engine::Sprite title_;
    std::array<engine::Sprite, 2> arrows_;
    std::array<engine::Sprite, most> marks_;
    engine::Sprite word_;
};

}  // namespace game
