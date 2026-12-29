#pragma once
// The names that two players see of each other.
#include <cstddef>
#include <string>
#include <string_view>

namespace engine::network {

constexpr std::size_t longest_name = 12;

// In capitals, with only the letters that the menus have, and not longer than this
std::string clean_text(std::string_view text, std::size_t longest);
// The same for a name. PLAYER if nothing is left
std::string clean_name(std::string_view name);

}  // namespace engine::network
