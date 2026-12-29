#include "App/Settings/Settings.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace program {
namespace {

using engine::Toml;

template <class Kind>
const Kind& wanted(const Toml::Value& value, const char* what) {
    if (const Kind* const right = std::get_if<Kind>(&value)) return *right;
    throw WrongOption(std::string("needs ") + what);
}

template <bool Options::*member>
void flag(Options& options, const Toml::Value& value) {
    options.*member = wanted<bool>(value, "true or false");
}

template <int Options::*member>
void count(Options& options, const Toml::Value& value) {
    constexpr std::int64_t most = 1'000'000'000;
    const std::int64_t number = wanted<std::int64_t>(value, "a whole number");
    if (number < 0 || number > most) throw WrongOption("needs a number from 0");
    options.*member = static_cast<int>(number);
}

template <std::filesystem::path Options::*member>
void path(Options& options, const Toml::Value& value) {
    options.*member = wanted<std::string>(value, "a path in \"...\"");
}

template <std::size_t number, ButtonNames Options::*names = &Options::buttons>
void buttons(Options& options, const Toml::Value& value) {
    (options.*names)[number] = wanted<std::string>(value, "names of buttons in \"...\"");
}

const std::string& word(const Toml::Value& value) { return wanted<std::string>(value, "a word in \"...\""); }

struct Setting {
    const char* section;
    const char* key;
    const char* about;
    Toml::Value usual;
    void (*read)(Options&, const Toml::Value&);
};

const std::vector<Setting>& all_settings() {
    static const std::vector<Setting> all{
        {"speech", "language", "The language of texts and pictures: \"en\", \"fr\", \"de\", \"es\", \"it\", \"ja\" or \"ko\", if the data has it. Empty: that of the system. The options of the game change it", "",
         [](Options& options, const Toml::Value& value) { options.language = word(value); }},
        {"speech", "voices", "Who is heard: \"english\" or \"japanese\", if the data has it. The options of the game change it", "",
         [](Options& options, const Toml::Value& value) { options.voices = word(value); }},
        {"speech", "music", "Whose music is played: \"usa\" or \"japan\", if the data has it. The options of the game change it", "",
         [](Options& options, const Toml::Value& value) { options.music = word(value); }},
        {"picture", "size", "\"full\" (in its own proportions) or \"stretched\"; on the PSP also \"sharp\" and \"crisp\" (full with sharper pixels). The options of the game change it", "",
         [](Options& options, const Toml::Value& value) { options.size = screen_size(word(value)); }},
        {"picture", "borders", "\"black\" or \"glow\" (the colours of the picture), where it does not fill the screen. The options of the game change it", "black",
         [](Options& options, const Toml::Value& value) { options.borders = borders(word(value)); }},
        {"picture", "filter", "On a computer: \"none\" or \"grid\" (fine lines between the pixels). The options of the game change it", "none",
         [](Options& options, const Toml::Value& value) { options.filter = picture_filter(word(value)); }},
        {"picture", "full_screen", "On a computer: the whole screen instead of a window. How it was last is kept here", false, flag<&Options::full_screen>},
        {"buttons", "jump", "Which buttons do what; the options of the game change it. Names with commas between them, empty: as usual. PSP: CROSS CIRCLE SQUARE TRIANGLE L R SELECT START. Computer: keys, as X or LEFT SHIFT",
         "", buttons<0>},
        {"buttons", "attack", "", "", buttons<1>},
        {"buttons", "guard", "", "", buttons<2>},
        {"buttons", "charge", "", "", buttons<3>},
        {"buttons", "status", "", "", buttons<4>},
        {"buttons", "pause", "", "", buttons<5>},
        {"controls", "device", "On a computer with a controller: \"automatic\" (whatever was touched last), \"keyboard\" or \"controller\". The options of the game change it", "automatic",
         [](Options& options, const Toml::Value& value) { options.input_use = input_use(word(value)); }},
        {"controller_buttons", "jump", "On a computer, the same as [buttons] for the controller: A B X Y LB RB LT RT VIEW MENU LS RS (the last two: the sticks pressed down)", "",
         buttons<0, &Options::controller_buttons>},
        {"controller_buttons", "attack", "", "", buttons<1, &Options::controller_buttons>},
        {"controller_buttons", "guard", "", "", buttons<2, &Options::controller_buttons>},
        {"controller_buttons", "charge", "", "", buttons<3, &Options::controller_buttons>},
        {"controller_buttons", "status", "", "", buttons<4, &Options::controller_buttons>},
        {"controller_buttons", "pause", "", "", buttons<5, &Options::controller_buttons>},
        {"network", "name", "What another player sees of you over a network: up to 12 letters. Empty: PLAYER, on the PSP its nickname", "",
         [](Options& options, const Toml::Value& value) { options.player_name = word(value); }},
        {"network", "port", "The UDP port of a game that is open here. Both players need the same number, and over the internet the router has to let it through to this machine",
         std::int64_t{Options::usual_port},
         [](Options& options, const Toml::Value& value) {
             Options tried;
             count<&Options::port>(tried, value);
             if (tried.port < 1024 || tried.port > 65535) throw WrongOption("needs 1024 to 65535");
             options.port = tried.port;
         }},
        {"network", "address", "The other player's address that was entered last; the game keeps it", "",
         [](Options& options, const Toml::Value& value) { options.last_address = word(value).substr(0, 21); }},
        {"network", "connection", "On the PSP: which of its saved connections is used. The game keeps what was chosen last; empty: it asks", "",
         [](Options& options, const Toml::Value& value) { options.connection = word(value); }},
        {"psp", "clock", "Speed of the processor in MHz, 100 to 333. 0: as much as the game needs", std::int64_t{0},
         [](Options& options, const Toml::Value& value) {
             Options tried;
             count<&Options::clock>(tried, value);
             options.clock = tried.clock == 0 ? 0 : checked_clock(tried.clock);
         }},
        {"folders", "data", "The converted data of the game. Empty: where they usually are", "", path<&Options::assets>},
        {"folders", "saved_games", "Where the saved games are kept as files. Empty: the usual place", "",
         [](Options& options, const Toml::Value& value) {
             path<&Options::folder>(options, value);
             options.other_folder = !options.folder.empty();
         }},
    };
    return all;
}

bool replace(const engine::Files& files, const std::filesystem::path& path, const std::string& text) {
    return files.replace(path, {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()});
}

}  // namespace

Toml Settings::file() const {
    constexpr std::size_t most = 64 * 1024;
    if (!files_.exists(path_)) return Toml("");
    const auto file = files_.open(path_);
    if (file->size() > most) throw std::runtime_error("settings.toml is too long");
    std::string text(file->size(), '\0');
    file->read(0, {reinterpret_cast<std::uint8_t*>(text.data()), text.size()});
    return Toml(std::move(text));
}

void Settings::read(Options& options) const {
    const auto doubt = [&](int line, const std::string& what) { options.doubts.push_back("settings.toml, line " + std::to_string(line) + ", left out: " + what); };
    try {
        const Toml toml = file();
        for (const Toml::Mistake& mistake : toml.mistakes()) doubt(mistake.line, mistake.what);
        for (const Toml::Entry& entry : toml.entries()) {
            const auto is_it = [&](const Setting& setting) { return setting.section == entry.section && setting.key == entry.key; };
            const auto found = std::ranges::find_if(all_settings(), is_it);
            const std::string name = '[' + entry.section + "] " + entry.key;
            try {
                if (found != all_settings().end())
                    found->read(options, entry.value);
                else
                    doubt(entry.line, name + " is not known");
            } catch (const WrongOption& error) {
                doubt(entry.line, name + ' ' + error.what());
            }
        }
    } catch (const std::runtime_error& error) {  // no reason not to play
        options.doubts.push_back(std::string("settings.toml, left out: ") + error.what());
    }
}

bool Settings::write_first(engine::ScreenSize usual_size) const {
    if (files_.exists(path_)) return true;
    const std::string end(files_.line_end());
    std::string text = "# The settings of the game. Whatever is missing or not understood here is as usual; the log says so." + end;
    std::string_view section;
    for (const Setting& setting : all_settings()) {
        if (section != setting.section) text += end + '[' + setting.section + ']' + end;
        section = setting.section;
        const bool is_size = section == "picture" && std::string_view(setting.key) == "size";
        const Toml::Value usual = is_size ? Toml::Value(std::string(engine::name_of(usual_size))) : setting.usual;
        if (*setting.about != 0) text += std::string("# ") + setting.about + end;
        text += std::string(setting.key) + " = " + Toml::written(usual) + end;
    }
    return replace(files_, path_, text);
}

bool Settings::keep(std::string_view section, std::string_view key, const Toml::Value& value) const {
    try {
        Toml toml = file();
        toml.set(section, key, value, files_.line_end());
        return replace(files_, path_, toml.text());
    } catch (const std::runtime_error&) {
        return false;
    }
}

}  // namespace program
