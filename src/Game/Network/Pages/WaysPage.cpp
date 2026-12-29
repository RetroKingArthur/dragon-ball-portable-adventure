#include "Game/Network/Pages/WaysPage.hpp"

#include "Game/Network/Pages/ConnectionPage.hpp"
#include "Game/Network/Pages/WaitPage.hpp"

namespace game {

std::string name_of(NetworkPlay::Way way) {
    switch (way) {
    case NetworkPlay::Way::ad_hoc: return "AD HOC";
    case NetworkPlay::Way::same_network: return "SAME NETWORK";
    case NetworkPlay::Way::address: return "IP ADDRESS";
    }
    return {};
}

WaysPage::WaysPage(const ScreenTools& tools) : ListPage(tools, std::string(tools.words("FIGHT ANOTHER PLAYER"))) {
    std::vector<Line> lines;
    for (const auto way : {NetworkPlay::Way::ad_hoc, NetworkPlay::Way::same_network, NetworkPlay::Way::address}) {
        if (!network_.has(way)) continue;
        ways_.push_back(way);
        lines.push_back({word(name_of(way)), {}});
    }
    if (lines.empty()) lines.push_back({word("NO NETWORK HERE"), {}});
    set_lines(std::move(lines));
}

NetworkPage::Next WaysPage::step(const Input& input) {
    if (!input.pressed.has(Action::back)) return ListPage::step(input);
    sound(menu_sound::back);
    return {.what = Next::What::main_menu, .page = nullptr};
}

NetworkPage::Next WaysPage::choose(std::size_t line) {
    if (line >= ways_.size()) return stay();
    sound(menu_sound::choose);
    const NetworkPlay::Way way = ways_[line];
    if (way != NetworkPlay::Way::ad_hoc && !network_.knows_connection()) return go_to(std::make_unique<ConnectionPage>(tools_, way));
    return go_to(std::make_unique<RolePage>(tools_, way));
}

RolePage::RolePage(const ScreenTools& tools, NetworkPlay::Way way) : ListPage(tools, std::string(tools.words(name_of(way)))), way_(way) {
    std::vector<Line> lines{{word("OPEN A GAME"), {}}, {word("JOIN A GAME"), {}}};
    // Only a machine that has to be brought into a network first has something to choose here
    if (way != NetworkPlay::Way::ad_hoc && network_.connections().size() > 1) lines.push_back({word("OTHER CONNECTION"), {}});
    set_lines(std::move(lines));
}

NetworkPage::Next RolePage::choose(std::size_t line) {
    sound(menu_sound::choose);
    constexpr std::size_t other_connection = 2;
    if (line == other_connection) return go_to(std::make_unique<ConnectionPage>(tools_, way_));
    return go_to(open_network(tools_, {.way = way_, .opens_game = line == 0}));
}

}  // namespace game
