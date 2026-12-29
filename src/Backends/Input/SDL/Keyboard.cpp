#include "Backends/Input/SDL/Keyboard.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <utility>

namespace platforms::sdl {
namespace {

using engine::Action;

// These stay, whatever the player chooses
constexpr std::pair<SDL_Scancode, Action> fixed[]{
    {SDL_SCANCODE_RIGHT, Action::right},
    {SDL_SCANCODE_LEFT, Action::left},
    {SDL_SCANCODE_UP, Action::up},
    {SDL_SCANCODE_DOWN, Action::down},
    {SDL_SCANCODE_X, Action::confirm},
    {SDL_SCANCODE_Z, Action::back},
    {SDL_SCANCODE_ESCAPE, Action::back},
};

// In the menu, and in the settings with commas between the names
bool can_be_written(std::string_view name) {
    return !name.empty() && std::ranges::all_of(name, [](char letter) { return std::isalnum(static_cast<unsigned char>(letter)) != 0 || letter == ' ' || letter == '-' || letter == '.' || letter == '/' || letter == '+'; });
}

std::string in_capitals(std::string name) {
    for (char& letter : name) letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return name;
}

// A picture of a key has room for three letters
std::string short_name(int key, std::string_view label) {
    switch (key) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER: return "ENT";
    case SDL_SCANCODE_SPACE: return "SPC";
    case SDL_SCANCODE_BACKSPACE: return "BSP";
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT: return "SHF";
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL: return "CTL";
    case SDL_SCANCODE_PAGEUP: return "PUP";
    case SDL_SCANCODE_PAGEDOWN: return "PDN";
    default: break;
    }
    constexpr std::string_view keypad = "KEYPAD ";
    if (label.starts_with(keypad)) return 'K' + std::string(label.substr(keypad.size(), 1));
    return std::string(label.substr(0, 3));
}

bool is_arrow(int key) { return key >= SDL_SCANCODE_RIGHT && key <= SDL_SCANCODE_UP; }

// The arrows move, and these belong to the window or to the system
bool can_be_chosen(int key) {
    const bool is_function_key = key >= SDL_SCANCODE_F1 && key <= SDL_SCANCODE_F12;
    const bool is_of_system = key == SDL_SCANCODE_ESCAPE || key == SDL_SCANCODE_LALT || key == SDL_SCANCODE_RALT || key == SDL_SCANCODE_LGUI || key == SDL_SCANCODE_RGUI || key == SDL_SCANCODE_CAPSLOCK;
    return !is_function_key && !is_arrow(key) && !is_of_system && can_be_written(SDL_GetScancodeName(static_cast<SDL_Scancode>(key)));
}

// Whoever plays with a controller may still make the sound louder
bool is_to_play_with(int key) {
    const bool is_of_sound = key == SDL_SCANCODE_MUTE || key == SDL_SCANCODE_VOLUMEUP || key == SDL_SCANCODE_VOLUMEDOWN || key > SDL_SCANCODE_RGUI;
    return is_arrow(key) || (!is_of_sound && can_be_chosen(key));
}

}  // namespace

engine::Actions Keyboard::held() {
    engine::Actions actions;
    if ((SDL_GetModState() & SDL_KMOD_ALT) != 0) return actions;
    const bool* const state = SDL_GetKeyboardState(nullptr);
    for (const auto& [key, action] : fixed)
        if (state[key]) actions.set(action);
    for (const auto& [key, action] : map_.uses())
        if (state[key]) actions.set(action);
    return actions;
}

bool Keyboard::asks_for_other_size() {
    const bool now = SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_F10];
    return !std::exchange(size_key_before_, now) && now;
}

// Only what an address is made of. The colon has its place beside the dot or two keys further, with or without SHIFT
void Keyboard::take_key(std::uint32_t key, bool with_shift) {
    constexpr std::size_t most = 32;  // when nobody asks for it
    char letter = 0;
    if (key >= SDLK_0 && key <= SDLK_9)
        letter = static_cast<char>(key);
    else if (key >= SDLK_KP_1 && key <= SDLK_KP_9)
        letter = static_cast<char>('1' + (key - SDLK_KP_1));
    else if (key == SDLK_KP_0)
        letter = '0';
    else if (key == SDLK_PERIOD)
        letter = with_shift ? ':' : '.';
    else if (key == SDLK_KP_PERIOD || key == SDLK_KP_COMMA)
        letter = '.';
    else if (key == SDLK_SEMICOLON || key == SDLK_COLON)
        letter = ':';
    else if (key == SDLK_BACKSPACE)
        letter = '\b';
    if (letter != 0 && typed_.size() < most) typed_ += letter;
}

bool Keyboard::was_used() {
    int count = 0;
    const bool* const state = SDL_GetKeyboardState(&count);
    seen_.resize(static_cast<std::size_t>(count));
    // With these a key is meant for the window or the system
    const bool is_for_others = (SDL_GetModState() & (SDL_KMOD_ALT | SDL_KMOD_GUI)) != 0;
    bool used = false;
    for (int key = 0; key < count; ++key) {
        const bool before = seen_[static_cast<std::size_t>(key)];
        if (state[key] == before) continue;
        seen_[static_cast<std::size_t>(key)] = state[key];
        used |= !before && !is_for_others && is_to_play_with(key);
    }
    return used;
}

engine::ButtonMap Keyboard::usual() {
    return engine::ButtonMap({{SDL_SCANCODE_X, Action::jump},
                              {SDL_SCANCODE_Z, Action::attack},
                              {SDL_SCANCODE_A, Action::guard},
                              {SDL_SCANCODE_S, Action::charge},
                              {SDL_SCANCODE_BACKSPACE, Action::menu},
                              {SDL_SCANCODE_RETURN, Action::pause}});
}

std::optional<int> Keyboard::newly_pressed() {
    int count = 0;
    const bool* const state = SDL_GetKeyboardState(&count);
    const std::vector<bool> before = std::exchange(chosen_before_, std::vector<bool>(state, state + count));
    for (int key = 0; key < static_cast<int>(before.size()); ++key)
        if (state[key] && !before[static_cast<std::size_t>(key)] && can_be_chosen(key)) return key;
    return std::nullopt;
}

std::string Keyboard::name_of(int key) const { return in_capitals(SDL_GetScancodeName(static_cast<SDL_Scancode>(key))); }

// Where Z and Y have changed places, the player sees his own
std::string Keyboard::label_of(int key) const {
    const std::string own = in_capitals(SDL_GetKeyName(SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(key), SDL_KMOD_NONE, false)));
    return own.size() == 1 && can_be_written(own) ? own : name_of(key);
}

engine::ButtonSign Keyboard::sign_of(Action action) const {
    const int key = action == Action::confirm ? SDL_SCANCODE_X : action == Action::back ? SDL_SCANCODE_Z : map_.buttons_of(action).front();
    return {engine::ButtonSign::Kind::key, short_name(key, label_of(key))};
}

std::optional<int> Keyboard::button_named(std::string_view name) const {
    const SDL_Scancode key = SDL_GetScancodeFromName(std::string(name).c_str());  // large or small letters
    return key != SDL_SCANCODE_UNKNOWN && can_be_chosen(key) ? std::optional(static_cast<int>(key)) : std::nullopt;
}

}  // namespace platforms::sdl
