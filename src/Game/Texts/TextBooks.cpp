#include "Game/Texts/TextBooks.hpp"

#include <array>
#include <cstdio>
#include <stdexcept>

namespace game {
namespace {

constexpr std::uint16_t code_of(TextCommand command) { return static_cast<std::uint16_t>(command); }

const std::map<std::string, TextCommand> with_value{
    {"space", TextCommand::space}, {"delay", TextCommand::delay}, {"down", TextCommand::down}, {"value", TextCommand::value}};
const std::map<std::string, TextCommand> without_value{
    {"page", TextCommand::new_page},
    {"slide none", TextCommand::slide_none},
    {"slide above", TextCommand::slide_from_above},
    {"slide below", TextCommand::slide_from_below},
    {"slide left", TextCommand::slide_from_left},
};

std::string name_of_book(int number) {
    if (number == 18) return "new-things";
    if (number == 19) return "lessons";
    std::array<char, 16> name{};
    std::snprintf(name.data(), name.size(), "story-%02d", number);
    return name.data();
}

}  // namespace

std::string_view TextBooks::first_letter(std::string_view text) {
    const auto byte = static_cast<unsigned char>(text.front());
    return text.substr(0, byte < 0x80 ? 1 : byte < 0xe0 ? 2 : byte < 0xf0 ? 3 : 4);
}

TextBooks::TextBooks(const engine::Assets& assets) : assets_(assets) { load_again(); }

void TextBooks::load_again() {
    letters_.clear();
    codes_.clear();
    books_.clear();
    const engine::Json file = assets_.texts("letters");
    for (const engine::Json& entry : file.list()) {
        const auto number = [&](const char* name) { return entry[name].whole(); };
        codes_[entry["text"].text()] = static_cast<std::uint16_t>(code_of_letter(static_cast<int>(letters_.size())));
        letters_.push_back({{static_cast<std::uint16_t>(number("animation")), static_cast<std::uint8_t>(number("variant"))}, number("tiles"), number("before"),
                            number("width")});
    }
}

const Letter* TextBooks::find(const std::string& name) const {
    const auto found = codes_.find(name);
    return found == codes_.end() ? nullptr : &letter(found->second);
}

const std::vector<Text>& TextBooks::book(int number) {
    const auto [place, is_new] = books_.try_emplace(number);
    if (is_new) {
        const engine::Json file = assets_.texts(name_of_book(number));
        for (const engine::Json& text : file.list()) place->second.push_back(read(text.text()));
    }
    return place->second;
}

Text TextBooks::read(const std::string& text) const {
    constexpr std::uint16_t normal_space = 5;
    Text codes;
    for (std::size_t at = 0; at < text.size();) {
        if (text[at] == '{') {
            const std::size_t end = text.find('}', at);
            if (end == std::string::npos) throw std::runtime_error("a brace without an end in \"" + text + '"');
            read_braces(text.substr(at, end + 1 - at), codes);
            at = end + 1;
        } else if (text[at] == ' ') {
            codes.insert(codes.end(), {code_of(TextCommand::space), normal_space});
            ++at;
        } else if (text[at] == '\n') {
            codes.push_back(code_of(TextCommand::new_line));
            ++at;
        } else {
            const std::string letter(first_letter(std::string_view(text).substr(at)));
            const auto found = codes_.find(letter);
            if (found == codes_.end()) throw std::runtime_error("there is no letter \"" + letter + '"');
            codes.push_back(found->second);
            at += letter.size();
        }
    }
    codes.push_back(code_of(TextCommand::end));
    return codes;
}

void TextBooks::read_braces(const std::string& braces, Text& to) const {
    if (const auto sign = codes_.find(braces); sign != codes_.end()) return to.push_back(sign->second);
    const std::string inside = braces.substr(1, braces.size() - 2);
    if (const auto command = without_value.find(inside); command != without_value.end()) return to.push_back(code_of(command->second));
    const std::size_t space = inside.find(' ');
    const std::string name = inside.substr(0, space);
    const auto command = with_value.find(name);
    if (space == std::string::npos || (command == with_value.end() && name != "code")) throw std::runtime_error("a text cannot " + braces);
    if (command != with_value.end()) to.push_back(code_of(command->second));
    to.push_back(static_cast<std::uint16_t>(std::stoi(inside.substr(space))));
}

}  // namespace game
