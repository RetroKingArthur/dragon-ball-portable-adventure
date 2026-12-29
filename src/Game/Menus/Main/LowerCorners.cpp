#include "Game/Menus/Main/LowerCorners.hpp"

#include "Game/Menus/MenuSprites.hpp"
#include "Game/Texts/OwnWords.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr MenuPanel::Box lower_line{8, 136, 216, 24};
constexpr int version_x = 30, version_y = 143;  // just between the third row of items and the frame
constexpr MenuPanel::Box button{172, 143, 44, 15};  // a longer word makes it wider to the left
constexpr MenuPanel::Box question{48, 56, 144, 64};
constexpr MenuPanel::Box no{66, 90, 48, 15};
constexpr MenuPanel::Box yes{126, 90, 48, 15};
constexpr int text_y = 74;

MenuPanel::Look look(bool is_chosen) { return is_chosen ? MenuPanel::Look::chosen : MenuPanel::Look::other; }

}  // namespace

LowerCorners::LowerCorners(const ScreenTools& tools)
    : tools_(tools), corners_(tools, lower_line, MenuPanel::Frame::none), question_(tools, question) {}

bool LowerCorners::has_quit() const { return tools_.choices != nullptr && tools_.choices->can_quit(); }

void LowerCorners::choose(bool on) {
    is_chosen_ = on;
    is_shown_ = false;
}

void LowerCorners::show() {
    if (is_shown_ || tools_.choices == nullptr) return;
    is_shown_ = true;
    corners_.clear();
    if (const std::string version = tools_.choices->version(); !version.empty()) corners_.write("V" + version, version_x, version_y, MenuPanel::Look::other);
    if (has_quit()) draw_quit();
    corners_.show(tools_.display);
}

void LowerCorners::draw_quit() {
    const std::string_view text = tools_.words("QUIT");
    MenuPanel::Box place = button;
    constexpr int frame = 8;
    const int more = std::max(corners_.width_of(text) + frame - place.width, 0);
    place.x -= more;
    place.width += more;
    corners_.draw_button(text, place, look(is_chosen_));
}

void LowerCorners::hide() {
    if (is_shown_) MenuPanel::hide(tools_.display);
    is_shown_ = false;
}

void LowerCorners::ask() {
    is_shown_ = false;  // the question has the same layer
    says_yes_ = false;
    show_question();
}

void LowerCorners::show_question() {
    question_.clear();
    const std::string_view text = tools_.words("QUIT THE GAME?");
    question_.write(text, question.x + (question.width - question_.width_of(text)) / 2, text_y, MenuPanel::Look::chosen);
    question_.draw_button(tools_.words("NO"), no, look(!says_yes_));
    question_.draw_button(tools_.words("YES"), yes, look(says_yes_));
    question_.show(tools_.display);
}

LowerCorners::Answer LowerCorners::react(const Input& input) {
    if (input.pressed.has(Action::left) || input.pressed.has(Action::right)) {
        tools_.sound.start(menu_sound::move);
        says_yes_ = !says_yes_;
        show_question();
    }
    if (input.pressed.has(Action::confirm)) {
        tools_.sound.start(says_yes_ ? menu_sound::start : menu_sound::back);
        return says_yes_ ? Answer::quit : Answer::stay;
    }
    if (!input.pressed.has(Action::back)) return Answer::none;
    tools_.sound.start(menu_sound::back);
    return Answer::stay;
}

void LowerCorners::quit() { tools_.choices->quit(); }

}  // namespace game
