#pragma once
// The texts of the game. Each is a row of codes: letters, and commands between them. Tools/Assets/texts.py says how they are written in the files.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"

#include <map>
#include <string_view>

namespace game {

// Those with a value have it in the next code
enum class TextCommand : int {
    space = 0x151,     // value: how wide
    delay = 0x152,     // value: half steps
    new_line = 0x153,
    new_page = 0x154,  // after a button
    end = 0x155,
    down = 0x156,      // value: how far
    value = 0x157,
    slide_none = 0x159,
    slide_from_above = 0x15a,
    slide_from_below = 0x15b,
    slide_from_left = 0x15c,
};

using Text = std::vector<std::uint16_t>;

struct Letter {
    engine::AnimationName animation;
    int tiles = 0;   // how many it needs
    int before = 0;  // free pixels, but not at the start of a line
    int width = 0;
};

class TextBooks {
public:
    explicit TextBooks(const engine::Assets& assets);

    void load_again();  // in the language that the assets speak now

    // It stays where it is
    const Text& text(int book, int number) { return this->book(book).at(static_cast<std::size_t>(number)); }
    int count(int book) { return static_cast<int>(this->book(book).size()); }
    bool is_letter(int code) const { return number_of(code) < static_cast<int>(letters_.size()) && !is_command(code); }
    const Letter& letter(int code) const { return letters_[static_cast<std::size_t>(number_of(code))]; }
    // As it stands in the files: a letter, or a sign as {A}. Null: the language has no such one
    const Letter* find(const std::string& name) const;
    static std::string_view first_letter(std::string_view text);  // can have several bytes

private:
    // The codes of the commands lie in the middle of the letters, when a language has as many as Japanese
    static constexpr int first_command = static_cast<int>(TextCommand::space);
    static constexpr int after_commands = static_cast<int>(TextCommand::slide_from_left) + 1;
    static bool is_command(int code) { return code >= first_command && code < after_commands; }
    static int number_of(int code) { return code < after_commands ? code : code - (after_commands - first_command); }
    static int code_of_letter(int number) { return number < first_command ? number : number + (after_commands - first_command); }

    const std::vector<Text>& book(int number);
    Text read(const std::string& text) const;
    void read_braces(const std::string& name, Text& to) const;

    const engine::Assets& assets_;
    std::vector<Letter> letters_;
    std::map<std::string, std::uint16_t> codes_;  // of the letters, as they stand in the files
    std::map<int, std::vector<Text>> books_;
};

}  // namespace game
