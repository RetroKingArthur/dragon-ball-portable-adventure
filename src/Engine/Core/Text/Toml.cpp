#include "Engine/Core/Text/Toml.hpp"

#include <algorithm>
#include <charconv>
#include <optional>
#include <stdexcept>
#include <utility>

namespace engine {
namespace {

struct Wrong : std::runtime_error {
    using std::runtime_error::runtime_error;
};

bool is_space(char letter) { return letter == ' ' || letter == '\t'; }
bool is_of_name(char letter) {
    return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') || letter == '_' || letter == '-';
}

// One line, from left to right
class Line {
public:
    Line(std::string_view text, std::size_t begin) : text_(text), begin_(begin) {}

    std::size_t place() const { return begin_ + at_; }  // in the whole text
    bool take(char letter) {
        if (!sees(letter)) return false;
        ++at_;
        return true;
    }
    void skip_spaces() {
        while (at_ < text_.size() && is_space(text_[at_])) ++at_;
    }
    bool is_over() {
        skip_spaces();
        return at_ == text_.size() || text_[at_] == '#';
    }
    std::string name() {
        skip_spaces();
        const std::size_t from = at_;
        while (at_ < text_.size() && is_of_name(text_[at_])) ++at_;
        if (from == at_) throw Wrong("a name is missing");
        return std::string(text_.substr(from, at_ - from));
    }
    Toml::Value value() {
        if (sees('"')) return text();
        if (sees('\'')) return plain_text();
        const std::size_t from = at_;
        while (at_ < text_.size() && !is_space(text_[at_]) && text_[at_] != '#') ++at_;
        const std::string_view word = text_.substr(from, at_ - from);
        if (word == "true") return true;
        if (word == "false") return false;
        return number(word);
    }

private:
    bool sees(char letter) const { return at_ < text_.size() && text_[at_] == letter; }

    std::string text() {
        std::string result;
        for (++at_; at_ < text_.size(); ++at_) {
            const char letter = text_[at_];
            if (letter == '"') return ++at_, result;
            if (letter != '\\') {
                result += letter;
                continue;
            }
            constexpr std::string_view names = "\"\\nt", meant = "\"\\\n\t";
            const std::size_t which = ++at_ < text_.size() ? names.find(text_[at_]) : std::string_view::npos;
            if (which == std::string_view::npos) throw Wrong("in \"...\" a \\ may only stand before \" \\ n t; '...' takes everything as it is");
            result += meant[which];
        }
        throw Wrong("the text has no \" at its end");
    }
    std::string plain_text() {
        const std::size_t from = ++at_;
        const std::size_t end = text_.find('\'', from);
        if (end == std::string_view::npos) throw Wrong("the text has no ' at its end");
        at_ = end + 1;
        return std::string(text_.substr(from, end - from));
    }
    static std::int64_t number(std::string_view word) {
        std::string digits(word);
        for (std::size_t i = 1; i + 1 < digits.size(); ++i)
            if (digits[i] == '_') digits.erase(i--, 1);
        if (digits.starts_with('+')) digits.erase(0, 1);
        std::int64_t number = 0;
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
        if (digits.empty() || error != std::errc{} || end != digits.data() + digits.size()) throw Wrong("a value has to be true, false, a whole number, or text in \"...\"");
        return number;
    }

    std::string_view text_;
    std::size_t begin_;
    std::size_t at_ = 0;
};

}  // namespace

Toml::Toml(std::string text) : text_(std::move(text)) { read(); }

void Toml::read() {
    entries_.clear();
    places_.clear();
    mistakes_.clear();
    std::optional<std::string> section{""};  // none: its own line was wrong, so nobody knows where the next ones belong
    int number = 0;
    constexpr std::string_view byte_order_mark = "\xef\xbb\xbf";  // some editors put it at the beginning
    for (std::size_t begin = text_.starts_with(byte_order_mark) ? byte_order_mark.size() : 0; begin < text_.size();) {
        ++number;
        const std::size_t end = std::min(text_.find('\n', begin), text_.size());
        std::string_view whole = std::string_view(text_).substr(begin, end - begin);
        if (whole.ends_with('\r')) whole.remove_suffix(1);
        Line line(whole, begin);
        begin = end + 1;
        const bool is_section = !line.is_over() && line.take('[');
        try {
            if (is_section) {
                section.reset();
                std::string name = line.name();
                line.skip_spaces();
                if (!line.take(']')) throw Wrong("a section is written [name]");
                section = std::move(name);
            } else if (!line.is_over()) {
                Entry entry{.line = number, .section = section.value_or("?"), .key = line.name(), .value = {}};
                line.skip_spaces();
                if (!line.take('=')) throw Wrong("after the name a = is missing");
                line.skip_spaces();
                Place place{.begin = line.place(), .end = 0};
                entry.value = line.value();
                place.end = line.place();
                if (!line.is_over()) throw Wrong("there is more behind the value");
                if (!section) throw Wrong("it belongs to a section that is not understood");
                if (std::ranges::any_of(entries_, [&](const Entry& other) { return other.section == entry.section && other.key == entry.key; })) throw Wrong(entry.key + " is there already");
                entries_.push_back(std::move(entry));
                places_.push_back(place);
                continue;
            }
            if (!line.is_over()) throw Wrong("there is more behind it");
        } catch (const Wrong& wrong) {
            mistakes_.push_back({number, wrong.what()});
        }
    }
}

std::string Toml::written(const Value& value) {
    if (const bool* const yes = std::get_if<bool>(&value)) return *yes ? "true" : "false";
    if (const std::int64_t* const number = std::get_if<std::int64_t>(&value)) return std::to_string(*number);
    std::string result = "\"";
    for (const char letter : std::get<std::string>(value)) {
        if (letter == '"' || letter == '\\') result += '\\';
        if (letter == '\n' || letter == '\t')
            result += letter == '\n' ? "\\n" : "\\t";
        else
            result += letter;
    }
    return result + '"';
}

void Toml::set(std::string_view section, std::string_view key, const Value& value, std::string_view line_end) {
    const auto is_it = [&](const Entry& entry) { return entry.section == section && entry.key == key; };
    if (const auto found = std::ranges::find_if(entries_, is_it); found != entries_.end()) {
        const Place place = places_[static_cast<std::size_t>(found - entries_.begin())];
        text_.replace(place.begin, place.end - place.begin, written(value));
        return read();
    }
    const std::size_t first = text_.find('\n');
    const std::string end(first == std::string::npos ? line_end : first > 0 && text_[first - 1] == '\r' ? "\r\n" : "\n");
    const std::string line = std::string(key) + " = " + written(value);
    // Behind the last one of its section
    for (std::size_t i = entries_.size(); i-- > 0;) {
        if (entries_[i].section != section) continue;
        const std::size_t after = text_.find('\n', places_[i].end);
        if (after == std::string::npos)
            text_ += end + line + end;
        else
            text_.insert(after + 1, line + end);
        return read();
    }
    if (!text_.empty() && !text_.ends_with('\n')) text_ += end;
    if (!text_.empty()) text_ += end;
    text_ += '[' + std::string(section) + ']' + end + line + end;
    read();
}

}  // namespace engine
