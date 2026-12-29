#pragma once
// After a life is lost: go on or give up? When there is no life left, or in a game without lives, only GAME OVER.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Screens/Stage.hpp"

#include <array>
#include <vector>

namespace game {

// "Continue?" falls into the picture from above, bounces, and falls out of it when the answer is no
class FallingText final : public Screen {
public:
    explicit FallingText(engine::Sprite& text) : text_(text) {}
    bool step(const Input& input) override;
    void fall_out();

private:
    enum class State : std::uint8_t { falls_in, stands, falls_out };

    void fall();

    engine::Sprite& text_;
    State state_ = State::falls_in;
    int y_ = -0x800;  // in 1/64
    int speed_ = 0;
    int bounces_ = 0;
};

// The answer was yes: the colours go to white, while the level behind them gets as bright as they are
class GoOnFade final : public Screen {
public:
    static constexpr int steps = 30;
    GoOnFade(const ScreenTools& tools);
    void begin() override;
    bool step(const Input& input) override;

private:
    const ScreenTools& tools_;
    int shade_;  // in 1/256
    int speed_;
    int time_ = 0;
};

class GameOver final : public Screen {
public:
    // The kinds of games that can be lost
    enum class Lost : std::uint8_t { level, fight, survival, boss_parade, small_fry };
    GameOver(const ScreenTools& tools, Lost what);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, load, choose, take_life, face_blinks, begin_fade, wait_for_fade, give_up, text_falls_out, load_end, show_end, end_stays, end_fades };

    bool has_lives() const { return lost_ == Lost::level || lost_ == Lost::fight; }
    bool is_fight() const { return lost_ == Lost::fight || lost_ == Lost::survival; }
    void load_sprites();
    void show_lives();
    void load();
    void show_picture();
    void choose(const Input& input);
    void take_life();
    void blink(const Input& input);
    void begin_fade();
    void give_up();
    void show_end();
    bool end_stays(const Input& input);
    void draw();
    void swap_answer_colours(int palette);
    void leave();
    void end_story();

    const ScreenTools& tools_;
    Lost lost_;
    bool was_chosen_;  // from the list of levels, not in the story
    State state_ = State::start;
    MenuLayout layout_;
    engine::Display::Setting setting_before_;
    std::array<engine::Sprite, 9> sprites_;
    int lives_ = 0;
    int answer_ = 0;  // 0: go on, 1: give up
    int time_ = 0;
    int blinks_ = 0;
    bool yes_is_seen_ = true;
    bool is_over_ = false;
    FallingText* text_ = nullptr;
    std::unique_ptr<Companion> text_runs_;
    std::unique_ptr<Companion> fade_;
};

}  // namespace game
