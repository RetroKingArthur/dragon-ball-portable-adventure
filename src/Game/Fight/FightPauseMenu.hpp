#pragma once
// The menu while a fight stands still: go on or leave, and in the story and between two players whether that is really meant. In the story it also has a
// line for the main menu.
#include "Game/Fight/FightData.hpp"
#include "Game/Screens/Stage.hpp"

#include <vector>

namespace game {

class FightPauseMenu {
public:
    struct Answer {
        bool goes_on = false;
        bool leaves = false;
        bool to_main_menu = false;
    };
    enum class Kind : std::uint8_t { fight, story, two_players };
    // `first_room`: the first tiles of the sprites that nobody uses, in bytes
    FightPauseMenu(const ScreenTools& tools, const FightData& data, int first_room, Kind kind)
        : tools_(tools), data_(data), first_room_(first_room), kind_(kind) {}

    Answer step(const Input& input);
    // What the menu does
    int number() const { return static_cast<int>(state_); }

private:
    enum class State : std::uint8_t { opens = 1, at_go_on, at_leave, asks, at_no, at_yes, at_quit };

    void load(const std::vector<FightData::Piece>& pieces);
    bool asks_again() const { return kind_ != Kind::fight; }  // before leaving
    bool has_quit_line() const { return kind_ == Kind::story; }
    void add_quit_line();
    void colour_lines();
    void show();
    void move_to(State line, bool sounds = true);
    Answer choose_way(const Input& input);
    Answer choose_answer(const Input& input);

    const ScreenTools& tools_;
    const FightData& data_;
    int first_room_;
    std::vector<std::uint8_t> question_;  // tiles with our own one
    Kind kind_;
    State state_ = State::opens;
    bool quits_ = false;  // the line for the main menu was chosen
    std::vector<engine::Sprite> sprites_;
};

}  // namespace game
