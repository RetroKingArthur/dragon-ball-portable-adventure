#include "Game/Network/Pages/GamesPage.hpp"

#include "Game/Network/Pages/MessagePage.hpp"
#include "Game/Network/Pages/WaitPage.hpp"

namespace game {

GamesPage::GamesPage(const ScreenTools& tools, NetworkPlan plan) : ListPage(tools, std::string(tools.words("OPEN GAMES"))), plan_(plan) {}

void GamesPage::write(MenuPanel& panel) const {
    ListPage::write(panel);
    if (is_empty()) write_in_middle(panel, word("SEARCHING") + ' ' + std::to_string(shown_seconds_), 94, MenuPanel::Look::chosen);
}

NetworkPage::Next GamesPage::step(const Input& input) {
    if (network_.state() != NetworkPlay::State::searches) return go_to(std::make_unique<MessagePage>(tools_));
    if (input.pressed.has(Action::pause)) return go_back();
    const int seconds = network_.seconds_left().value_or(0);
    const bool is_later = std::exchange(shown_seconds_, seconds) != seconds;
    std::vector<NetworkPlay::FoundGame> now = network_.found_games();
    if (now == games_) {
        Next next = ListPage::step(input);
        return next.what == Next::What::stays && is_later ? look_different() : std::move(next);
    }
    games_ = std::move(now);
    std::vector<Line> lines;
    for (const NetworkPlay::FoundGame& game : games_) {
        if (game.other_version)
            lines.push_back({word("OTHER VERSION"), {}});
        else
            lines.push_back({game.name, {}});
    }
    set_lines(std::move(lines));
    return look_different();
}

NetworkPage::Next GamesPage::choose(std::size_t line) {
    sound(menu_sound::choose);
    network_.join(line);
    return go_to(std::make_unique<WaitPage>(tools_, plan_));
}

}  // namespace game
