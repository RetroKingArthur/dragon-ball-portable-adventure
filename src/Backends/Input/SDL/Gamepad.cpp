#include "Backends/Input/SDL/Gamepad.hpp"

#include <SDL3/SDL.h>

#include <utility>

namespace platforms::sdl {
namespace {

constexpr std::pair<SDL_GamepadButton, PadButton> usual_buttons[]{
    {SDL_GAMEPAD_BUTTON_SOUTH, PadButton::a},
    {SDL_GAMEPAD_BUTTON_EAST, PadButton::b},
    {SDL_GAMEPAD_BUTTON_WEST, PadButton::x},
    {SDL_GAMEPAD_BUTTON_NORTH, PadButton::y},
    {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, PadButton::lb},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PadButton::rb},
    {SDL_GAMEPAD_BUTTON_BACK, PadButton::view},
    {SDL_GAMEPAD_BUTTON_START, PadButton::menu},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK, PadButton::ls},
    {SDL_GAMEPAD_BUTTON_RIGHT_STICK, PadButton::rs},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, PadButton::right},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, PadButton::left},
    {SDL_GAMEPAD_BUTTON_DPAD_UP, PadButton::up},
    {SDL_GAMEPAD_BUTTON_DPAD_DOWN, PadButton::down},
};

PadButton by_letter(SDL_GamepadButtonLabel letter, PadButton otherwise) {
    switch (letter) {
    case SDL_GAMEPAD_BUTTON_LABEL_A: return PadButton::a;
    case SDL_GAMEPAD_BUTTON_LABEL_B: return PadButton::b;
    case SDL_GAMEPAD_BUTTON_LABEL_X: return PadButton::x;
    case SDL_GAMEPAD_BUTTON_LABEL_Y: return PadButton::y;
    default: return otherwise;
    }
}

}  // namespace

bool Lever::look(int value) {
    constexpr int pressed = 16000;
    constexpr int let_go = 12000;
    is_pressed_ = value > (is_pressed_ ? let_go : pressed);
    return is_pressed_;
}

void Gamepad::Close::operator()(SDL_Gamepad* gamepad) const { SDL_CloseGamepad(gamepad); }

Gamepad::Gamepad(std::uint32_t number) : number_(number), gamepad_(SDL_OpenGamepad(number)) {
    if (!is_open()) return;
    for (const auto& [button, ours] : usual_buttons) buttons_.emplace_back(button, by_letter(SDL_GetGamepadButtonLabel(gamepad_.get(), button), ours));
}

PadMake Gamepad::make() const {
    switch (SDL_GetGamepadType(gamepad_.get())) {
    case SDL_GAMEPAD_TYPE_XBOX360: return PadMake::xbox_360;
    case SDL_GAMEPAD_TYPE_XBOXONE: return PadMake::xbox;
    case SDL_GAMEPAD_TYPE_PS3: return PadMake::playstation_3;
    case SDL_GAMEPAD_TYPE_PS4: return PadMake::playstation_4;
    case SDL_GAMEPAD_TYPE_PS5: return PadMake::playstation_5;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return PadMake::nintendo;
    case SDL_GAMEPAD_TYPE_GAMECUBE: return PadMake::gamecube;
    default: return PadMake::unknown;
    }
}

bool Gamepad::look() {
    const PadButtons before = std::exchange(held_, read());
    // What was already held when it came was not pressed for the game
    return std::exchange(was_looked_at_, true) && (held_ & ~before) != 0;
}

PadButtons Gamepad::read() {
    PadButtons held = 0;
    const auto set = [&](PadButton button, bool on) {
        if (on) held |= bit_of(button);
    };
    for (const auto& [button, ours] : buttons_) set(ours, SDL_GetGamepadButton(gamepad_.get(), static_cast<SDL_GamepadButton>(button)));
    const auto axis = [&](SDL_GamepadAxis which) { return static_cast<int>(SDL_GetGamepadAxis(gamepad_.get(), which)); };
    set(PadButton::lt, left_trigger_.look(axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER)));
    set(PadButton::rt, right_trigger_.look(axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)));
    const int x = axis(SDL_GAMEPAD_AXIS_LEFTX);
    const int y = axis(SDL_GAMEPAD_AXIS_LEFTY);
    set(PadButton::right, right_.look(x));
    set(PadButton::left, left_.look(-x));
    set(PadButton::up, up_.look(-y));
    set(PadButton::down, down_.look(y));
    return held;
}

}  // namespace platforms::sdl
