#include "Game/Network/AddressEntry.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int dots_of_address = 3;
constexpr std::size_t digits_of_number = 3;

}  // namespace

int AddressEntry::dots() const { return static_cast<int>(std::ranges::count(text_, '.')); }

std::string_view AddressEntry::last_number() const {
    const std::size_t sign = text_.find_last_of(".:");
    return sign == std::string::npos ? std::string_view(text_) : std::string_view(text_).substr(sign + 1);
}

bool AddressEntry::add(char letter) {
    if (letter >= '0' && letter <= '9') return add_digit(letter);
    if (last_number().empty() || has_port()) return false;
    if (letter == '.' ? dots() == dots_of_address : letter != ':' || dots() != dots_of_address) return false;
    text_ += letter;
    return true;
}

bool AddressEntry::add_digit(char digit) {
    const std::string_view before = last_number();
    if (!has_port() && before.size() == digits_of_number) {
        if (dots() == dots_of_address) return false;
        text_ += '.';
        text_ += digit;
        return true;
    }
    // Those beginning with 224 are for groups, and the one with 0 is nobody
    const bool is_first = !has_port() && dots() == 0;
    const int most = has_port() ? 65535 : is_first ? 223 : 255;
    const bool may_be_zero = !has_port() && !is_first;
    if (before.empty() ? digit == '0' && !may_be_zero : before.front() == '0') return false;
    int number = 0;
    for (const char one : before) number = number * 10 + (one - '0');
    if (number * 10 + (digit - '0') > most) return false;
    text_ += digit;
    return true;
}

bool AddressEntry::take_back() {
    if (text_.empty()) return false;
    text_.pop_back();
    return true;
}

bool AddressEntry::is_complete() const { return dots() == dots_of_address && !last_number().empty(); }

}  // namespace game
