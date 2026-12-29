#include "Engine/Network/Finding/PlayerName.hpp"

namespace engine::network {

std::string clean_text(std::string_view text, std::size_t longest) {
    constexpr std::string_view signs = "0123456789 -.+?";
    std::string clean;
    for (char letter : text) {
        if (letter >= 'a' && letter <= 'z') letter = static_cast<char>(letter - 'a' + 'A');
        const bool is_known = (letter >= 'A' && letter <= 'Z') || signs.find(letter) != std::string_view::npos;
        const bool is_first_space = letter == ' ' && clean.empty();
        if (is_known && !is_first_space && clean.size() < longest) clean += letter;
    }
    while (!clean.empty() && clean.back() == ' ') clean.pop_back();
    return clean;
}

std::string clean_name(std::string_view name) {
    const std::string clean = clean_text(name, longest_name);
    return clean.empty() ? "PLAYER" : clean;
}

}  // namespace engine::network
