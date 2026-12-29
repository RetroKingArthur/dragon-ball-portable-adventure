#pragma once
// Addresses of the internet as the player reads and enters them: 192.168.1.20, or 192.168.1.20:28519 with another port than the usual one.
#include "Engine/Interfaces/Network.hpp"

namespace engine::network {

constexpr std::size_t longest_address = 21;

// Only the four numbers, also those of a mask; takes them from the front of the text
std::optional<std::array<std::uint8_t, 6>> take_four_numbers(std::string_view& text);
std::string write_address(const NetworkAddress& address);  // without the port
std::optional<NetworkAddress> read_address(std::string_view text, std::uint16_t usual_port);

}  // namespace engine::network
