#include "Game/Network/Pages/MessagePage.hpp"

namespace game {
namespace {

std::string_view text_for(const NetworkPlay& network) {
    switch (network.ending()) {
    case NetworkPlay::Ending::none: return "THE NETWORK IS CLOSED";
    case NetworkPlay::Ending::other_has_left: return "THE OTHER PLAYER\nHAS LEFT";
    case NetworkPlay::Ending::silent: return "THE CONNECTION IS LOST";
    case NetworkPlay::Ending::not_in_step: return "THE TWO GAMES HAVE NOT\nSTAYED THE SAME";
    case NetworkPlay::Ending::no_answer: return "NO ANSWER.\nIS THE GAME OPEN?";
    case NetworkPlay::Ending::other_version: return "THE OTHER PLAYER HAS\nANOTHER VERSION";
    case NetworkPlay::Ending::full: return "SOMEBODY ELSE\nPLAYS THERE ALREADY";
    case NetworkPlay::Ending::nobody: return "NOBODY WAS FOUND";
    case NetworkPlay::Ending::no_network: return "NO NETWORK:";
    }
    return {};
}

}  // namespace

MessagePage::MessagePage(const ScreenTools& tools) : NetworkPage(tools) {
    const std::string text = word(text_for(network_));
    const std::size_t end = text.find('\n');
    lines_[0] = text.substr(0, end);
    if (end != std::string::npos) lines_[1] = text.substr(end + 1);
    if (network_.ending() == NetworkPlay::Ending::no_network) lines_[1] = word(network_.trouble());
}

void MessagePage::write(MenuPanel& panel) const {
    constexpr int first_y = 82;
    constexpr int distance = 14;
    write_in_middle(panel, lines_[0], first_y, MenuPanel::Look::chosen);
    write_in_middle(panel, lines_[1], first_y + distance, MenuPanel::Look::chosen);
}

NetworkPage::Next MessagePage::step(const Input& input) {
    return input.pressed.has(Action::confirm) || input.pressed.has(Action::back) || input.pressed.has(Action::pause) ? go_back() : stay();
}

}  // namespace game
