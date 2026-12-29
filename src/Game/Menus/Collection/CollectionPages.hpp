#pragma once
// Three pages of six by three things. What has been found shows its picture, and a text below when the cursor is on it.
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Saving/Save.hpp"

namespace game {

class CollectionPages {
public:
    enum class Move { none, over_the_top, under_the_bottom };

    CollectionPages(const ScreenTools& tools, MenuSprites& sprites) : tools_(tools), layout_(tools.assets, "collection-pages"), sprites_(sprites) {}

    void load_sprites();
    void read_found();
    void turn(const Input& input);
    // `open_ends`: above and below the things there is something else to go to
    Move move(const Input& input, bool open_ends);
    // `chosen`: the cursor and the arrows are shown
    void draw(bool chosen);

private:
    static constexpr int columns = 6, lines = 3, on_page = columns * lines, pages = Unlocks::count / on_page;

    struct Arrow {
        engine::Sprite sprite;
        int pressed = 0;  // steps that it still looks so
    };

    void draw_things(bool chosen);
    void draw_text();
    void draw_arrow(Arrow& arrow, int side, bool more);

    const ScreenTools& tools_;
    MenuLayout layout_;
    MenuSprites& sprites_;
    std::array<bool, Unlocks::count> found_{};
    int page_ = 0, column_ = 0, line_ = 0;

    std::array<engine::Sprite, on_page> things_;
    std::array<Arrow, 2> arrows_;
    std::array<engine::Sprite, 3> number_sign_;
    std::array<engine::Sprite, 2> digits_;
    engine::Sprite cursor_, text_;
};

}  // namespace game
