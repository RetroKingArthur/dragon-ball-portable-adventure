#include "Backends/Input/PSPCtrl/Pad.hpp"

#include <pspctrl.h>

#include <utility>

namespace platforms::psp {
namespace {

using engine::Action;

// These stay, whatever the player chooses
constexpr std::pair<unsigned, Action> fixed[]{
    {PSP_CTRL_RIGHT, Action::right},
    {PSP_CTRL_LEFT, Action::left},
    {PSP_CTRL_UP, Action::up},
    {PSP_CTRL_DOWN, Action::down},
    {PSP_CTRL_CROSS, Action::confirm},
    {PSP_CTRL_CIRCLE, Action::back},
};

struct Button {
    unsigned bit;
    const char* name;
};
constexpr Button buttons[]{
    {PSP_CTRL_CROSS, "CROSS"}, {PSP_CTRL_CIRCLE, "CIRCLE"}, {PSP_CTRL_SQUARE, "SQUARE"}, {PSP_CTRL_TRIANGLE, "TRIANGLE"},
    {PSP_CTRL_LTRIGGER, "L"},  {PSP_CTRL_RTRIGGER, "R"},    {PSP_CTRL_SELECT, "SELECT"}, {PSP_CTRL_START, "START"},
};

const Button* find(int number) {
    for (const Button& button : buttons)
        if (static_cast<int>(button.bit) == number) return &button;
    return nullptr;
}

constexpr int stick_middle = 128;
constexpr int stick_limit = 64;

SceCtrlData read() {
    static const bool ready = [] {
        sceCtrlSetSamplingCycle(0);
        sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
        return true;
    }();
    static_cast<void>(ready);
    SceCtrlData state{};
    sceCtrlPeekBufferPositive(&state, 1);
    return state;
}

}  // namespace

engine::Actions Pad::held() {
    const SceCtrlData state = read();
    engine::Actions actions;
    for (const auto& [key, action] : fixed)
        if ((state.Buttons & key) != 0) actions.set(action);
    for (const auto& [button, action] : map_.uses())
        if ((state.Buttons & static_cast<unsigned>(button)) != 0) actions.set(action);
    // The stick counts only while the cross is left alone, so opposite directions never come together
    if ((state.Buttons & (PSP_CTRL_LEFT | PSP_CTRL_RIGHT)) == 0) {
        if (state.Lx > stick_middle + stick_limit) actions.set(Action::right);
        if (state.Lx < stick_middle - stick_limit) actions.set(Action::left);
    }
    if ((state.Buttons & (PSP_CTRL_UP | PSP_CTRL_DOWN)) == 0) {
        if (state.Ly > stick_middle + stick_limit) actions.set(Action::down);
        if (state.Ly < stick_middle - stick_limit) actions.set(Action::up);
    }
    return actions;
}

engine::ButtonMap Pad::usual() {
    return engine::ButtonMap({{PSP_CTRL_CROSS, Action::jump},
                              {PSP_CTRL_CIRCLE, Action::attack},
                              {PSP_CTRL_SQUARE, Action::attack},
                              {PSP_CTRL_LTRIGGER, Action::guard},
                              {PSP_CTRL_RTRIGGER, Action::charge},
                              {PSP_CTRL_SELECT, Action::menu},
                              {PSP_CTRL_START, Action::pause}});
}

std::optional<int> Pad::newly_pressed() {
    const unsigned now = read().Buttons;
    const unsigned fresh = now & ~std::exchange(chosen_before_, now);
    for (const Button& button : buttons)
        if ((fresh & button.bit) != 0) return static_cast<int>(button.bit);
    return std::nullopt;
}

engine::ButtonSign Pad::sign_of(Action action) const {
    using Kind = engine::ButtonSign::Kind;
    const int button = action == Action::confirm ? PSP_CTRL_CROSS : action == Action::back ? PSP_CTRL_CIRCLE : map_.buttons_of(action).front();
    switch (button) {
    case PSP_CTRL_CROSS: return {Kind::cross, {}};
    case PSP_CTRL_CIRCLE: return {Kind::circle, {}};
    case PSP_CTRL_SQUARE: return {Kind::square, {}};
    case PSP_CTRL_TRIANGLE: return {Kind::triangle, {}};
    case PSP_CTRL_LTRIGGER: return {Kind::shoulder, "L"};
    case PSP_CTRL_RTRIGGER: return {Kind::shoulder, "R"};
    case PSP_CTRL_SELECT: return {Kind::key, "SEL"};
    default: return {Kind::key, "STA"};
    }
}

std::string Pad::name_of(int button) const {
    const Button* const found = find(button);
    return found == nullptr ? "" : found->name;
}

std::optional<int> Pad::button_named(std::string_view name) const {
    for (const Button& button : buttons)
        if (button.name == name) return static_cast<int>(button.bit);
    return std::nullopt;
}

}  // namespace platforms::psp
