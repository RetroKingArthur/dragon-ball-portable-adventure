#include "Engine/Input/ButtonMap.hpp"

#include <algorithm>

namespace engine {
namespace {

std::vector<int> buttons_in(const std::vector<ButtonMap::Use>& uses, Action action) {
    std::vector<int> buttons;
    for (const ButtonMap::Use& use : uses)
        if (use.action == action) buttons.push_back(use.button);
    return buttons;
}

}  // namespace

std::vector<int> ButtonMap::buttons_of(Action action) const { return buttons_in(uses_, action); }
std::vector<int> ButtonMap::usual_buttons_of(Action action) const { return buttons_in(usual_, action); }

void ButtonMap::give(Action action, int button) {
    const std::vector<int> before = buttons_of(action);
    const auto loser = std::ranges::find(uses_, button, &Use::button);
    const bool is_taken = loser != uses_.end() && loser->action != action;
    const Action loses = is_taken ? loser->action : action;
    std::erase_if(uses_, [&](const Use& use) { return use.action == action || use.button == button; });
    uses_.push_back({button, action});
    if (is_taken && buttons_of(loses).empty())
        for (const int free : before) uses_.push_back({free, loses});
}

bool ButtonMap::take(std::vector<Use> uses) {
    for (const Use& use : usual_)
        if (buttons_in(uses, use.action).empty()) return false;
    for (const Use& use : uses)
        if (std::ranges::count(uses, use.button, &Use::button) != 1) return false;
    uses_ = std::move(uses);
    return true;
}

}  // namespace engine
