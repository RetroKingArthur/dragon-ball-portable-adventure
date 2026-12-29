#include "App/Settings/Options.hpp"

#include "App/Settings/Settings.hpp"

#include <algorithm>
#include <charconv>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace program {
namespace {

constexpr const char* package_name = "dragonball.data";

int clock(const std::string& text) {
    int megahertz = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), megahertz);
    return checked_clock(error == std::errc{} && end == text.data() + text.size() ? megahertz : 0);
}

bool is_full(std::string_view text) {
    if (text != "full" && text != "usual") throw WrongOption("needs usual or full");
    return text == "full";
}

void read(Options& options, const std::vector<std::string>& words) {
    for (std::size_t i = 0; i < words.size(); ++i) {
        const std::string& word = words[i];
        const auto value = [&]() -> const std::string& {
            if (i + 1 == words.size()) throw WrongOption(word + " needs something after it");
            return words[++i];
        };
        // With the name of the option in front of what is wrong
        const auto chosen = [&](auto choose) {
            const std::string& text = value();
            try {
                return choose(text);
            } catch (const WrongOption& error) {
                throw WrongOption(word + ' ' + error.what());
            }
        };
        if (word == "--window")
            options.full_screen = chosen(is_full);
        else if (word == "--clock")
            options.clock = chosen(clock);
        else if (word == "--screen")
            options.size = chosen(screen_size);
        else if (word == "--folder") {
            options.folder = value();
            options.other_folder = true;
        } else if (word == "--assets")
            options.assets = value();
        else if (word.starts_with("-"))
            throw WrongOption("unknown option: " + word);
        // Anything else is the ROM, which was needed once
    }
}

// The first of these places that exists
std::filesystem::path find(const engine::Files& files, std::initializer_list<std::filesystem::path> places) {
    for (const auto& place : places)
        if (files.exists(place)) return place;
    return *(places.end() - 1);
}

}  // namespace

engine::ScreenSize screen_size(std::string_view name) {
    for (std::size_t i = 0; i < engine::screen_size_names.size(); ++i)
        if (engine::screen_size_names[i] == name) return static_cast<engine::ScreenSize>(i);
    throw WrongOption("needs sharp, full, stretched or crisp");
}

engine::Borders borders(std::string_view name) {
    if (name == engine::name_of(engine::Borders::black)) return engine::Borders::black;
    if (name == engine::name_of(engine::Borders::glow)) return engine::Borders::glow;
    throw WrongOption("needs black or glow");
}

engine::PictureFilter picture_filter(std::string_view name) {
    const auto found = std::ranges::find(engine::picture_filter_names, name);
    if (found == engine::picture_filter_names.end()) throw WrongOption("needs none or grid");
    return static_cast<engine::PictureFilter>(found - engine::picture_filter_names.begin());
}

engine::InputUse input_use(std::string_view name) {
    for (const InputUseName& one : input_uses)
        if (one.name == name) return one.use;
    throw WrongOption("needs automatic, keyboard or controller");
}

int checked_clock(int megahertz) {
    if (megahertz < 100 || megahertz > 333) throw WrongOption("needs 100 to 333");
    return megahertz;
}

const char* const usage = "usage: dragonball [--folder PATH] [--assets PATH] [--screen SIZE]\n"
                          "  --folder PATH   where saved games are kept\n"
                          "  --assets PATH   the data of the game, dragonball.data\n"
                          "  --screen SIZE   sharp, full, stretched or crisp (full with sharper pixels, on the PSP); the last one chosen in the game is kept\n"
                          "  --window HOW    usual, or full for the whole screen; how it was last is kept\n"
                          "  --clock MHZ     speed of the processor, where it can be chosen (100 to 333)";

// The data: as an option, in the folder of the saved games, in data/, or beside the program
Options read_options(int count, char** arguments, const engine::Files& files) {
    const std::vector<std::string> words(arguments + (count > 0 ? 1 : 0), arguments + count);
    if (words.size() == 1 && (words[0] == "--help" || words[0] == "-h")) return {.help = true};
    Options asked;
    read(asked, words);  // first: they say in which folder the settings are
    Options options;
    options.settings_folder = asked.folder.empty() ? files.own_folder() : asked.folder;
    Settings(options.settings_folder, files).read(options);
    read(options, words);  // the command line has the last word
    if (options.folder.empty()) options.folder = options.settings_folder;
    if (options.assets.empty()) options.assets = find(files, {options.folder / package_name, std::filesystem::path("data") / package_name, files.program_folder() / package_name});
    return options;
}

}  // namespace program
