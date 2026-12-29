#pragma once
// What the program is asked to do: by the file settings.toml (App/Settings/Settings.hpp), and by the command line, which has the last word.
#include "Engine/Interfaces/InputChoice.hpp"
#include "Engine/Interfaces/Services.hpp"

#include <array>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace program {

struct ButtonAction {
    engine::Action action;
    const char* name;  // in the settings
};
inline constexpr std::array<ButtonAction, 6> button_actions{{{engine::Action::jump, "jump"},
                                                             {engine::Action::attack, "attack"},
                                                             {engine::Action::guard, "guard"},
                                                             {engine::Action::charge, "charge"},
                                                             {engine::Action::menu, "status"},
                                                             {engine::Action::pause, "pause"}}};

// Of the machine, by their names with commas between them; empty: the usual ones. In the order of button_actions
using ButtonNames = std::array<std::string, button_actions.size()>;

struct InputUseName {
    engine::InputUse use;
    const char* name;  // in the settings
    const char* in_menu;
};
inline constexpr std::array<InputUseName, 3> input_uses{{{engine::InputUse::automatic, "automatic", "AUTOMATIC"},
                                                         {engine::InputUse::keyboard, "keyboard", "KEYBOARD"},
                                                         {engine::InputUse::controller, "controller", "CONTROLLER"}}};

struct Options {
    bool help = false;
    std::filesystem::path assets;  // the converted data of the game
    std::filesystem::path folder;  // for saved games
    std::filesystem::path settings_folder;
    bool other_folder = false;     // not the usual one
    int clock = 0;            // speed of the processor in MHz, where it can be chosen; 0: as much as the game needs
    std::optional<engine::ScreenSize> size;
    engine::Borders borders = engine::Borders::black;
    engine::PictureFilter filter = engine::PictureFilter::none;  // where there are any
    bool full_screen = false;  // instead of a window, where there are any
    std::string language, voices, music;  // as the data calls them; empty: what fits best
    ButtonNames buttons;  // where there are a keyboard and a controller, those of the keyboard
    ButtonNames controller_buttons;
    engine::InputUse input_use = engine::InputUse::automatic;
    // For playing with others over a network
    static constexpr int usual_port = 28519;
    std::string player_name;  // what they see; empty: the one of the machine that is meant for others, or PLAYER
    int port = usual_port;    // UDP, of a game that is open here
    std::string last_address;
    std::string connection;  // of several that the machine knows, the one that was chosen last
    std::vector<std::string> doubts;  // about lines of the settings that were left out, for the log
};

struct WrongOption : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// These throw WrongOption
engine::ScreenSize screen_size(std::string_view name);
engine::Borders borders(std::string_view name);
engine::PictureFilter picture_filter(std::string_view name);
int checked_clock(int megahertz);
engine::InputUse input_use(std::string_view name);

extern const char* const usage;

Options read_options(int count, char** arguments, const engine::Files& files);

}  // namespace program
