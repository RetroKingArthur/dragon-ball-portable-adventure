#pragma once
// The upper part of the screen that Select opens in a level: lives, points, and the two things to do there.
#include "Game/Menus/MenuSprites.hpp"

namespace game {

class LevelStatusPanel {
public:
    enum class Entry { back_to_level, character };

    LevelStatusPanel(const ScreenTools& tools, MenuSprites& sprites) : tools_(tools), layout_(tools.assets, "level-status"), sprites_(sprites) {}

    void load_sprites();
    void read_numbers();
    // After another character was chosen
    void load_face();

    Entry entry() const { return entry_; }
    void change_entry() { entry_ = entry_ == Entry::back_to_level ? Entry::character : Entry::back_to_level; }
    bool can_change_entry() const { return tools_.stage.level_status().character_can_change; }

    void draw(bool chosen);

private:
    void draw_entries();
    void draw_lives();
    void draw_points();
    void draw_digit(engine::Sprite& sprite, int value, int x);

    const ScreenTools& tools_;
    MenuLayout layout_;
    MenuSprites& sprites_;
    Entry entry_ = Entry::back_to_level;
    std::array<int, 2> lives_{};
    std::array<int, 9> points_{};

    engine::Sprite hand_, face_, lives_sign_, points_sign_;
    std::array<engine::Sprite, 2> entries_, lives_digits_;
    std::array<engine::Sprite, 9> points_digits_;
};

}  // namespace game
