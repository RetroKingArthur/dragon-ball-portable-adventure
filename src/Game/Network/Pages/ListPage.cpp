#include "Game/Network/Pages/ListPage.hpp"

#include "Game/Network/Pages/WaysPage.hpp"

namespace game {
namespace {

constexpr int title_y = 58;

}  // namespace

void NetworkPage::write_in_middle(MenuPanel& panel, std::string_view text, int y, MenuPanel::Look look) {
    panel.write(text, middle - panel.width_of(text) / 2, y, look);
}

NetworkPage::Next NetworkPage::go_back() const {
    sound(menu_sound::back);
    network_.leave();
    return go_to(std::make_unique<WaysPage>(tools_));
}

void ListPage::write(MenuPanel& panel) const {
    write_in_middle(panel, title_, title_y);
    lines_.write(panel);
}

MenuPlace ListPage::ball() const { return lines_.empty() ? ball_below : MenuPlace{ball_x, lines_.middle_of_chosen()}; }

NetworkPage::Next ListPage::step(const Input& input) {
    if (input.pressed.has(Action::back)) return go_back();
    if (lines_.empty()) return stay();
    if (input.pressed.has(Action::confirm)) return choose(lines_.chosen());
    if (!lines_.move(input)) return stay();
    sound(menu_sound::move);
    return look_different();
}

}  // namespace game
