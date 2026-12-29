#pragma once
#include <cstdint>
#include <span>
#include <vector>

namespace tools {

// What Engine/Assets/Package/Squeezed.hpp reads back. Slow: it looks for the smallest
std::vector<std::uint8_t> squeezed(std::span<const std::uint8_t> bytes);

}  // namespace tools
