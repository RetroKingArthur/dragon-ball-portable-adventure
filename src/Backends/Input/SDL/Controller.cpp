#include "Backends/Input/SDL/Controller.hpp"

#include "Backends/Input/SDL/PadNames.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <utility>

namespace platforms::sdl {
namespace {

using engine::Action;

// These stay, whatever the player chooses
constexpr std::pair<PadButton, Action> fixed[]{
    {PadButton::right, Action::right},
    {PadButton::left, Action::left},
    {PadButton::up, Action::up},
    {PadButton::down, Action::down},
    {PadButton::a, Action::confirm},
    {PadButton::b, Action::back},
};

// Those that can be chosen, in the order of PadButton
constexpr std::array<std::string_view, 12> names{"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "VIEW", "MENU", "LS", "RS"};

bool is_same(std::string_view one, std::string_view other) {
    return std::ranges::equal(one, other, [](unsigned char a, unsigned char b) { return std::toupper(a) == std::toupper(b); });
}

}  // namespace

engine::Actions Controller::held() {
    const PadButtons now = pressed_now();
    engine::Actions actions;
    for (const auto& [button, action] : fixed)
        if ((now & bit_of(button)) != 0) actions.set(action);
    for (const auto& [button, action] : map_.uses())
        if ((now & bit_of(static_cast<PadButton>(button))) != 0) actions.set(action);
    return actions;
}

bool Controller::was_used() {
    bool used = false;
    for (std::size_t i = 0; i < gamepads_.size(); ++i) {
        if (!gamepads_[i].look()) continue;
        used_ = i;
        used = true;
    }
    return used;
}

void Controller::came(std::uint32_t number) {
    if (std::ranges::find(gamepads_, number, &Gamepad::number) != gamepads_.end()) return;
    if (Gamepad gamepad(number); gamepad.is_open()) gamepads_.push_back(std::move(gamepad));
}

bool Controller::went(std::uint32_t number) {
    const auto found = std::ranges::find(gamepads_, number, &Gamepad::number);
    if (found == gamepads_.end()) return false;
    const auto place = static_cast<std::size_t>(found - gamepads_.begin());
    gamepads_.erase(found);
    const bool was_used = place == used_;
    if (was_used)
        used_ = 0;
    else if (place < used_)
        --used_;
    return was_used;
}

engine::ButtonMap Controller::usual() {
    const auto use = [](PadButton button, Action action) { return engine::ButtonMap::Use{static_cast<int>(button), action}; };
    return engine::ButtonMap({use(PadButton::a, Action::jump),
                              use(PadButton::x, Action::attack),
                              use(PadButton::b, Action::attack),
                              use(PadButton::lb, Action::guard),
                              use(PadButton::rb, Action::charge),
                              use(PadButton::view, Action::menu),
                              use(PadButton::menu, Action::pause)});
}

std::optional<int> Controller::newly_pressed() {
    const PadButtons now = pressed_now();
    const PadButtons fresh = now & ~std::exchange(chosen_before_, now);
    for (std::size_t i = 0; i < names.size(); ++i)
        if ((fresh & bit_of(static_cast<PadButton>(i))) != 0) return static_cast<int>(i);
    return std::nullopt;
}

engine::ButtonSign Controller::sign_of(Action action) const {
    if (action == Action::confirm) return sdl::sign_of(make(), PadButton::a);
    if (action == Action::back) return sdl::sign_of(make(), PadButton::b);
    return sdl::sign_of(make(), static_cast<PadButton>(map_.buttons_of(action).front()));
}

std::string Controller::label_of(int button) const { return std::string(sdl::label_of(make(), static_cast<PadButton>(button))); }

std::string Controller::name_of(int button) const { return std::string(names.at(static_cast<std::size_t>(button))); }

std::optional<int> Controller::button_named(std::string_view name) const {
    const auto found = std::ranges::find_if(names, [&](std::string_view one) { return is_same(one, name); });
    return found != names.end() ? std::optional(static_cast<int>(found - names.begin())) : std::nullopt;
}

}  // namespace platforms::sdl
