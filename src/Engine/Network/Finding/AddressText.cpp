#include "Engine/Network/Finding/AddressText.hpp"

#include <charconv>

namespace engine::network {
namespace {

// Takes a number from the front of the text
std::optional<int> take_number(std::string_view& text, int most) {
    int number = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc{} || number < 0 || number > most) return std::nullopt;
    text.remove_prefix(static_cast<std::size_t>(end - text.data()));
    return number;
}

bool take_sign(std::string_view& text, char sign) {
    if (text.empty() || text.front() != sign) return false;
    text.remove_prefix(1);
    return true;
}

}  // namespace

std::string write_address(const NetworkAddress& address) {
    std::string text;
    for (std::size_t i = 0; i < 4; ++i) text += (i == 0 ? "" : ".") + std::to_string(address.machine[i]);
    return text;
}

std::optional<std::array<std::uint8_t, 6>> take_four_numbers(std::string_view& text) {
    std::array<std::uint8_t, 6> numbers{};
    for (std::size_t i = 0; i < 4; ++i) {
        if (i != 0 && !take_sign(text, '.')) return std::nullopt;
        const auto part = take_number(text, 255);
        if (!part) return std::nullopt;
        numbers[i] = static_cast<std::uint8_t>(*part);
    }
    return numbers;
}

std::optional<NetworkAddress> read_address(std::string_view text, std::uint16_t usual_port) {
    const auto machine = take_four_numbers(text);
    if (!machine) return std::nullopt;
    NetworkAddress address{.machine = *machine, .port = usual_port};
    if (take_sign(text, ':')) {
        const auto port = take_number(text, 65535);
        if (!port || *port == 0) return std::nullopt;
        address.port = static_cast<std::uint16_t>(*port);
    }
    // Nobody and everybody are no single player
    const bool is_one = address.machine[0] != 0 && address.machine[0] < 224;
    return text.empty() && is_one ? std::optional(address) : std::nullopt;
}

}  // namespace engine::network
