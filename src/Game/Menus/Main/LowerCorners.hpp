#pragma once
// What the original does not have in its main menu: the version in the lower left corner, and QUIT in the right one with the question that follows, where the program can
// be left like that.
#include "Game/Menus/MenuPanel.hpp"
#include "Game/Screens/Stage.hpp"

namespace game {

class LowerCorners {
public:
    explicit LowerCorners(const ScreenTools& tools);

    bool has_quit() const;
    bool is_chosen() const { return is_chosen_; }
    void choose(bool on);

    // Nothing happens when it is seen already
    void show();
    // Its layer is needed for something else
    void hide();

    enum class Answer { none, stay, quit };
    void ask();
    Answer react(const Input& input);
    // The player has said yes, and nothing is seen any more
    void quit();

private:
    void draw_quit();
    void show_question();

    const ScreenTools& tools_;
    MenuPanel corners_, question_;
    bool is_chosen_ = false;
    bool is_shown_ = false;
    bool says_yes_ = false;
};

}  // namespace game
