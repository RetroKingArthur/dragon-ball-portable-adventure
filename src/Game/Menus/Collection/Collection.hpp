#pragma once
// Everything that was found, reached from the options. Select opens the same screen in a level, there with lives, points and the choice of the character.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/Collection/CollectionPages.hpp"
#include "Game/Menus/InLevel/LevelStatus.hpp"

#include <optional>

namespace game {

class Collection final : public Screen {
public:
    // `back_to_level`: brings the level back that it was opened from. Nothing: it was opened from the options
    explicit Collection(const ScreenTools& tools, std::function<void()> back_to_level = {});

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { load, fade_in, status, pages, character_box, begin_fade_out, fade_out, leave };

    // One part in each step. True when all is there.
    bool load();
    void load_pictures();
    void load_colours();
    void choose_in_status(const Input& input);
    void choose_in_pages(const Input& input);
    void open_character_box();
    void character_box();
    void begin_fade_out();
    void leave();
    void draw();

    const ScreenTools& tools_;
    std::function<void()> back_to_level_;
    MenuLayout layout_;
    engine::Fade fade_;
    MenuSprites sprites_;
    CollectionPages pages_;
    std::optional<LevelStatusPanel> status_;  // only in a level
    State state_ = State::load;
    int loaded_ = 0;
    bool in_status_;
    std::uint8_t answer_ = 0;  // of the box

    std::array<engine::Sprite, 4> title_;
    std::unique_ptr<Companion> background_;
    std::unique_ptr<Companion> box_;
};

}  // namespace game
