#include "Engine/Assets/Formats/Json.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <stdexcept>

namespace engine {

class JsonReader {
public:
    explicit JsonReader(std::string_view text) : text_(text) {}

    Json whole_file() {
        Json result = value();
        if (skip_spaces(); at_ != text_.size()) fail("something behind the end");
        return result;
    }

private:
    [[noreturn]] void fail(const std::string& what) const {
        const auto line = std::count(text_.begin(), text_.begin() + static_cast<std::ptrdiff_t>(std::min(at_, text_.size())), '\n') + 1;
        throw std::runtime_error("JSON, line " + std::to_string(line) + ": " + what);
    }
    void skip_spaces() { at_ = std::min(text_.find_first_not_of(" \t\r\n", at_), text_.size()); }
    bool take(char wanted) {
        skip_spaces();
        if (at_ == text_.size() || text_[at_] != wanted) return false;
        ++at_;
        return true;
    }
    void expect(char wanted) {
        if (!take(wanted)) fail(std::string("expected ") + wanted);
    }
    bool take_word(std::string_view word) {
        if (!text_.substr(at_).starts_with(word)) return false;
        at_ += word.size();
        return true;
    }

    Json value() {
        Json result;
        skip_spaces();
        if (take('{')) {
            Json::Members members;
            if (!take('}')) {
                do {
                    expect('"');
                    std::string name = string();
                    expect(':');
                    members.emplace_back(std::move(name), value());
                } while (take(','));
                expect('}');
            }
            result.value_ = std::move(members);
        } else if (take('[')) {
            Json::List list;
            if (!take(']')) {
                do list.push_back(value());
                while (take(','));
                expect(']');
            }
            result.value_ = std::move(list);
        } else if (take('"')) {
            result.value_ = string();
        } else if (take_word("true")) {
            result.value_ = true;
        } else if (take_word("false")) {
            result.value_ = false;
        } else if (!take_word("null")) {
            // Not std::from_chars: for numbers with a point it needs macOS 26
            const std::string digits(text_.substr(at_, text_.find_first_not_of("0123456789+-.eE", at_) - at_));
            char* end = nullptr;
            result.value_ = std::strtod(digits.c_str(), &end);
            if (digits.empty() || *end != '\0') fail("expected a value");
            at_ += digits.size();
        }
        return result;
    }

    // After the first quotation mark
    std::string string() {
        std::string result;
        while (true) {
            if (at_ == text_.size()) fail("a text without an end");
            const char now = text_[at_++];
            if (now == '"') return result;
            result += now == '\\' ? escaped() : std::string(1, now);
        }
    }

    std::string escaped() {
        if (at_ == text_.size()) fail("a text without an end");
        const char kind = text_[at_++];
        switch (kind) {
        case 'n': return "\n";
        case 't': return "\t";
        case 'r': return "\r";
        case 'b': return "\b";
        case 'f': return "\f";
        case 'u': return unicode();
        default: return std::string(1, kind);
        }
    }

    unsigned four_digits() {
        unsigned code = 0;
        const char* const start = text_.data() + at_;
        if (text_.size() - at_ < 4 || std::from_chars(start, start + 4, code, 16).ptr != start + 4) fail("expected four digits");
        at_ += 4;
        return code;
    }

    std::string unicode() {
        unsigned code = four_digits();
        if (code >= 0xd800 && code < 0xdc00 && take_word("\\u")) code = 0x10000 + ((code - 0xd800) << 10) + (four_digits() - 0xdc00);
        const auto byte = [](unsigned value) { return static_cast<char>(static_cast<unsigned char>(value)); };
        if (code < 0x80) return {byte(code)};
        if (code < 0x800) return {byte(0xc0 | code >> 6), byte(0x80 | (code & 63))};
        if (code < 0x10000) return {byte(0xe0 | code >> 12), byte(0x80 | (code >> 6 & 63)), byte(0x80 | (code & 63))};
        return {byte(0xf0 | code >> 18), byte(0x80 | (code >> 12 & 63)), byte(0x80 | (code >> 6 & 63)), byte(0x80 | (code & 63))};
    }

    std::string_view text_;
    std::size_t at_ = 0;
};

namespace {

template <class T, class Value>
const T& as(const Value& value, const char* what) {
    if (const T* found = std::get_if<T>(&value); found != nullptr) return *found;
    throw std::runtime_error(std::string("JSON: expected ") + what);
}

}  // namespace

Json Json::parse(std::string_view text) { return JsonReader(text).whole_file(); }

double Json::number() const {
    if (const int* const whole = std::get_if<int>(&value_); whole != nullptr) return *whole;
    return as<double>(value_, "a number");
}
bool Json::yes() const { return as<bool>(value_, "true or false"); }
const std::string& Json::text() const& { return as<std::string>(value_, "a text"); }
const Json::List& Json::list() const& { return as<List>(value_, "a list"); }
const Json::Members& Json::members() const& { return as<Members>(value_, "an object"); }

int Json::whole() const {
    if (const int* const whole = std::get_if<int>(&value_); whole != nullptr) return *whole;
    const double value = number();
    if (value != std::floor(value) || std::abs(value) > 2147483647.0) throw std::runtime_error("JSON: expected a whole number");
    return static_cast<int>(value);
}

const Json* Json::find(std::string_view name) const {
    for (const auto& [key, value] : members())
        if (key == name) return &value;
    return nullptr;
}

const Json& Json::operator[](std::string_view name) const& {
    if (const Json* found = find(name); found != nullptr) return *found;
    throw std::runtime_error("JSON: no member \"" + std::string(name) + '"');
}

}  // namespace engine
