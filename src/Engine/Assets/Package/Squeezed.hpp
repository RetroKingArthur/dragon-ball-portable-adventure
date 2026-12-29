#pragma once
// Bytes without what repeats itself: quick to read back, slow to make. The blocks are those of LZ4 without its rules for the end: a byte with two counts, so many
// bytes as they are, then how far back lies what follows once more.
#include <cstddef>
#include <cstdint>
#include <span>

namespace engine {

// For the tool that makes them, Tools/Package/Squeeze.hpp
namespace squeezed_form {
inline constexpr std::size_t shortest = 4;  // a shorter repetition saves nothing
inline constexpr std::size_t in_token = 15;  // the largest count there says that more follows
inline constexpr std::size_t in_byte = 255;
}  // namespace squeezed_form

// Fills all of `to`. Throws std::runtime_error when that is not what `from` holds
void unsqueeze(std::span<const std::uint8_t> from, std::span<std::uint8_t> to);

}  // namespace engine
