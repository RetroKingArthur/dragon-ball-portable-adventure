#pragma once
// The figure of a chosen fighter with his name on a bar. It comes in from his side of the screen, again whenever another one is chosen.
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Versus/Contestant.hpp"

namespace game {

class FighterCard final : public Screen {
public:
    static constexpr std::uint32_t size = 0x1240;  // room for its tiles

    FighterCard(const ScreenTools& tools, const FighterLooks& looks, Side side, const Contestant& contestant, std::uint32_t tiles);

    void begin() override { load(); }
    bool step(const Input& input) override;

private:
    void load();
    void load_colours(const FighterLook& look, bool other);
    void move();
    void draw();

    const ScreenTools& tools_;
    const FighterLooks& looks_;
    Side side_;
    const Contestant& contestant_;
    std::uint32_t tiles_;
    std::size_t shown_fighter_ = 0;
    bool shown_colours_ = false;  // the other ones; compared after each load, as in the original
    bool must_load_ = false;
    int x_ = 0;
    engine::Sprite figure_;
    engine::Sprite name_;
    engine::Sprite bar_;
};

}  // namespace game
