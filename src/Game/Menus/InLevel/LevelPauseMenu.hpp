#pragma once
// Start in a level: go on, or leave it after another question. On the way through the story there is also a line for the main menu, unless the menus
// are those of the original.
#include "Game/Menus/InLevel/LevelPause.hpp"
#include "Game/Screens/Stage.hpp"

namespace game {

class LevelPauseMenu final : public Screen {
public:
    enum class WayOut { map, main_menu };

    LevelPauseMenu(const ScreenTools& tools, LevelPause& level, WayOut way_out);
    ~LevelPauseMenu() override;

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { choice, question, leaves, fades_out };

    // False when the game goes on
    bool choose(const Input& input);
    void answer(const Input& input);
    // True when the cursor has moved, or would have
    bool move_cursor(const Input& input);
    void leave();
    int lines() const { return state_ == State::choice && has_quit_line_ ? 3 : 2; }
    void play(int sound);
    void show_choice();
    void show_question();
    void load_colours(const engine::Picture& box, int bright_line);

    const ScreenTools& tools_;
    LevelPause& level_;
    WayOut way_out_;
    bool has_quit_line_;
    bool quits_ = false;  // that line was chosen
    engine::Picture choice_;
    engine::Picture question_;
    State state_ = State::choice;
    int cursor_ = 0;
    engine::ScreenFade* fade_ = nullptr;
};

}  // namespace game
