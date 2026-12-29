#pragma once
// An address while it is entered, as 192.168.1.20 or 192.168.1.20:28519. It only takes what can still become an address: four numbers up to 255 with dots
// between them, and a port behind them if wanted.
#include <string>
#include <string_view>

namespace game {

class AddressEntry {
public:
    AddressEntry() = default;
    // As far as it is good
    explicit AddressEntry(std::string_view text) {
        for (const char letter : text)
            if (!add(letter)) return;
    }

    // A digit, a dot or a colon. False: it does not fit here, and nothing changes. A digit after three others begins the next number
    bool add(char letter);
    bool take_back();
    bool is_complete() const;
    const std::string& text() const { return text_; }

private:
    bool add_digit(char digit);
    bool has_port() const { return text_.find(':') != std::string::npos; }
    int dots() const;
    std::string_view last_number() const;

    std::string text_;
};

}  // namespace game
