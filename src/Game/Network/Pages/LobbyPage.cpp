#include "Game/Network/Pages/LobbyPage.hpp"

#include "Game/Network/Pages/MessagePage.hpp"

namespace game {
namespace {

constexpr int left = 34;
constexpr int title_y = 57;
constexpr int players_y = 73;
constexpr int delay_y = 100;
constexpr int choices_y = 117;
constexpr int distance = 13;

// What is felt of it in a fight, after the way there
std::string_view quality(int way_and_back) {
    constexpr int good = 60;
    constexpr int fair = 130;
    return way_and_back <= good ? "GOOD" : way_and_back <= fair ? "FAIR" : "SLOW";
}

}  // namespace

NetworkPage::Next LobbyPage::step(const Input& input) {
    if (network_.match()) {
        sound(menu_sound::start);
        return {.what = Next::What::match, .page = nullptr};
    }
    if (network_.state() != NetworkPlay::State::together) return go_to(std::make_unique<MessagePage>(tools_));
    if (input.pressed.has(Action::back)) return go_back();
    if (input.pressed.has(Action::confirm)) {
        if (at_leave_) return go_back();
        sound(menu_sound::choose);
        network_.set_ready(!shown_.own.ready, unlocked_in_fights(tools_.saves.now().unlocks));
    }
    const bool moves = input.repeated.has(Action::up) || input.repeated.has(Action::down);
    if (moves) {
        sound(menu_sound::move);
        at_leave_ = !at_leave_;
    }
    constexpr int now_and_then = 45;
    NetworkPlay::Lobby now = network_.lobby();
    if (++since_delay_ < now_and_then)
        now.way_and_back = shown_.way_and_back;
    else
        since_delay_ = 0;
    if (now == shown_ && !moves) return stay();
    shown_ = std::move(now);
    return look_different();
}

void LobbyPage::write(MenuPanel& panel) const {
    using Look = MenuPanel::Look;
    write_in_middle(panel, word("LOBBY"), title_y);
    int y = players_y;
    for (const NetworkPlay::Lobby::Player& player : {shown_.own, shown_.other}) {
        const std::string state = word(player.ready ? "READY" : "NOT READY");
        const Look look = player.ready ? Look::chosen : Look::other;
        panel.write(player.name, left, y, look);
        panel.write(state, text_end - panel.width_of(state), y, look);
        y += distance;
    }
    const std::string good = word(quality(shown_.way_and_back));
    panel.write(word("DELAY") + ' ' + std::to_string(shown_.way_and_back) + " MS", left, delay_y, Look::other);
    panel.write(good, text_end - panel.width_of(good), delay_y, Look::other);
    panel.write(word(shown_.own.ready ? "NOT READY YET" : "READY"), text_x, choices_y, at_leave_ ? Look::other : Look::chosen);
    panel.write(word("LEAVE"), text_x, choices_y + distance, at_leave_ ? Look::chosen : Look::other);
}

MenuPlace LobbyPage::ball() const {
    constexpr int middle_of_letters = 3;
    return {ball_x, choices_y + (at_leave_ ? distance : 0) + middle_of_letters};
}

}  // namespace game
