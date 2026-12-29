#pragma once
// A frame of any size, put together from nine sprites: corners, edges and the middle, each as often as it is needed.
#include "Game/Menus/MenuSprites.hpp"

namespace game {

class FrameBox final : public Screen {
public:
    struct Look {
        int palette;
        int order;
        // How often the middle is repeated
        int columns;
        int rows;
    };
    // In 1/256: whoever owns the two numbers can move the frame
    struct MovingPlace {
        const std::int32_t& x;
        const std::int32_t& y;
    };

    // `sprites` gives the room for its tiles
    FrameBox(const ScreenTools& tools, MenuSprites& sprites, const Look& look, int x, int y)
        : sprites_(tools), room_(&sprites), look_(look), layout_(tools.assets, "frame"), fixed_x_(x << 8), fixed_y_(y << 8), x_(fixed_x_), y_(fixed_y_) {}
    FrameBox(const ScreenTools& tools, MenuSprites& sprites, const Look& look, MovingPlace place)
        : sprites_(tools), room_(&sprites), look_(look), layout_(tools.assets, "frame"), x_(place.x), y_(place.y) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    void show_row(std::size_t first, int x, int y);

    MenuSprites sprites_;
    MenuSprites* room_;  // only while it begins
    Look look_;
    MenuLayout layout_;
    std::int32_t fixed_x_ = 0;
    std::int32_t fixed_y_ = 0;
    const std::int32_t& x_;
    const std::int32_t& y_;
    std::array<engine::Sprite, 9> parts_;
};

}  // namespace game
