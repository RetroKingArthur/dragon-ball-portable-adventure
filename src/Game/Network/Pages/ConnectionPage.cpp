#include "Game/Network/Pages/ConnectionPage.hpp"

#include "Game/Network/Pages/WaysPage.hpp"

namespace game {

ConnectionPage::ConnectionPage(const ScreenTools& tools, NetworkPlay::Way way) : ListPage(tools, std::string(tools.words("CONNECTION"))), way_(way) {
    std::vector<Line> lines;
    constexpr std::string_view without_name = "CONNECTION ";  // and a number
    for (const std::string& name : network_.connections()) lines.push_back({name.starts_with(without_name) ? word("CONNECTION") + name.substr(without_name.size() - 1) : name, {}});
    set_lines(std::move(lines));
}

NetworkPage::Next ConnectionPage::choose(std::size_t line) {
    sound(menu_sound::choose);
    network_.use_connection(line);
    return go_to(std::make_unique<RolePage>(tools_, way_));
}

}  // namespace game
