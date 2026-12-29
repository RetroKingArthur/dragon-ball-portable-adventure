#include "Game/Network/Pages/WaitPage.hpp"

#include "Game/Network/Pages/AddressPage.hpp"
#include "Game/Network/Pages/GamesPage.hpp"
#include "Game/Network/Pages/LobbyPage.hpp"
#include "Game/Network/Pages/MessagePage.hpp"
#include "Game/Network/Pages/WaysPage.hpp"

namespace game {
namespace {

std::string minutes(int seconds) {
    const std::string rest = std::to_string(seconds % 60);
    return std::to_string(seconds / 60) + (rest.size() == 1 ? ":0" : ":") + rest;
}

}  // namespace

std::unique_ptr<NetworkPage> open_network(const ScreenTools& tools, NetworkPlan plan) {
    if (plan.opens_game)
        tools.network->open_game(plan.way);
    else
        tools.network->search_games(plan.way);
    return std::make_unique<WaitPage>(tools, plan);
}

NetworkPage::Next WaitPage::step(const Input& input) {
    if (input.pressed.has(Action::back) || input.pressed.has(Action::pause)) return go_back();
    const NetworkPlay::State now = network_.state();
    switch (now) {
    case NetworkPlay::State::closed: return go_to(std::make_unique<WaysPage>(tools_));
    case NetworkPlay::State::ended: return go_to(std::make_unique<MessagePage>(tools_));
    case NetworkPlay::State::together:
        sound(menu_sound::start);
        return go_to(std::make_unique<LobbyPage>(tools_));
    case NetworkPlay::State::searches:
        if (plan_.way == NetworkPlay::Way::address) return go_to(std::make_unique<AddressPage>(tools_, plan_));
        return go_to(std::make_unique<GamesPage>(tools_, plan_));
    default: break;
    }
    const int seconds = network_.seconds_left().value_or(0);
    NetworkPlay::PublicAddress address = network_.public_address();
    if (now == shown_ && seconds == shown_seconds_ && address == shown_address_) return stay();
    shown_address_ = std::move(address);
    shown_ = now;
    shown_seconds_ = seconds;
    return look_different();
}

// For somebody in the same house and for somebody far away
void WaitPage::write_addresses(MenuPanel& panel) const {
    using State = NetworkPlay::PublicAddress::State;
    constexpr int home_y = 74, internet_y = 87, port_y = 100;
    const std::string home = network_.own_address();
    const NetworkPlay::PublicAddress& internet = shown_address_;
    write_in_middle(panel, home.empty() ? word("NO ADDRESS") : word("HOME") + ' ' + home, home_y, MenuPanel::Look::chosen);
    const bool is_open = internet.state == State::open;
    const std::string text = is_open ? internet.address : internet.state == State::asked ? word("ASKING") : word("NOT OPEN");
    write_in_middle(panel, word("INTERNET") + ' ' + text, internet_y, is_open ? MenuPanel::Look::chosen : MenuPanel::Look::other);
    // Seldom the router takes another number
    const bool differs = is_open && internet.port != network_.own_port();
    write_in_middle(panel, differs ? word("INTERNET PORT") + ' ' + internet.port : word("UDP PORT") + ' ' + network_.own_port(), port_y);
}

void WaitPage::write(MenuPanel& panel) const {
    constexpr int title_y = 58;
    constexpr int first_y = 80;
    constexpr int second_y = 94;
    constexpr int last_y = 117;
    write_in_middle(panel, word(name_of(plan_.way)), title_y);
    if (shown_ != NetworkPlay::State::waits) {
        write_in_middle(panel, word(shown_ == NetworkPlay::State::joins ? "ASKING FOR A PLACE" : "CONNECTING"), second_y, MenuPanel::Look::chosen);
        return;
    }
    if (plan_.way == NetworkPlay::Way::address) {
        write_addresses(panel);
    } else {
        write_in_middle(panel, word("YOUR GAME IS OPEN"), first_y, MenuPanel::Look::chosen);
        write_in_middle(panel, word("AS") + ' ' + network_.lobby().own.name, second_y, MenuPanel::Look::chosen);
    }
    write_in_middle(panel, word("WAITING") + ' ' + minutes(shown_seconds_), last_y);
}

}  // namespace game
