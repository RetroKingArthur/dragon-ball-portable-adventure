#pragma once
// The main menu. What is in it grows with the story.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/Main/LowerCorners.hpp"
#include "Game/Menus/MenuSprites.hpp"

namespace game {

class MainMenu final : public Screen {
public:
    enum class Item { story, fight, link, options, level_choice, extras };
    static constexpr int no_item = 7;

    MainMenu(const ScreenTools& tools, int cursor) : tools_(tools), layout_(tools.assets, "main-menu"), fade_(tools.display), sprites_(tools), corners_(tools), cursor_(cursor) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { load, fade_in, choose, chosen, box, character_box, ask_to_quit, begin_fade_out, fade_out, leave, quit };

    void load();
    bool react(const Input& input);
    void move_cursor(const Input& input);
    void show_corners();
    void ask_to_quit(const Input& input);
    void open_box();
    void box(const Input& input);
    void close_box();
    void character_box();
    Destination destination() const;
    void leave();
    void draw();

    static constexpr int most_items = 6;
    int items() const { return extended_ ? most_items : 4; }

    const ScreenTools& tools_;
    MenuLayout layout_;
    engine::Fade fade_;
    MenuSprites sprites_;
    LowerCorners corners_;
    State state_ = State::load;
    int loaded_ = 0;
    int background_steps_ = 0;  // since it was opened
    bool quits_ = false;
    bool extended_ = false;  // with the last two items
    int cursor_;
    // Answers of the boxes
    std::uint8_t story_character_ = 0;
    std::uint8_t fight_kind_ = 0;
    std::uint8_t extra_ = 0;
    std::uint8_t extra_character_ = 0;

    std::array<engine::Sprite, 2> title_, buttons_;
    std::array<engine::Sprite, most_items> texts_, frames_;
    std::unique_ptr<Companion> background_;
    std::unique_ptr<Companion> box_;
};

}  // namespace game
