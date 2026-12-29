#pragma once
// How a package begins, for whoever makes one and whoever reads it:
//
//     "DBAA"  version  number of entries  size of the list  its checksum
//     the list: name, place, size, how many bytes it takes there, their checksum
//     the entries: squeezed (Engine/Assets/Package/Squeezed.hpp), when they are smaller that way
//
// First those that all languages share, then what each has of its own ("fr:texts/lessons" stands for "texts/lessons"), at last the sounds, which are read only once.
// What is the same byte for byte lies there once.
#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace engine::package {

inline constexpr std::array<std::uint8_t, 4> letters{'D', 'B', 'A', 'A'};
inline constexpr std::uint32_t version = 4;
inline constexpr std::size_t head_size = 20;
inline const std::string languages_name = "languages";  // three lists of names
inline const std::string voices_name = "voices";
inline const std::string music_name = "music";
inline const std::string sounds_name = "sounds";

std::string own_name(const std::string& language, const std::string& name);
bool is_shared(const std::string& name);  // by all languages
bool is_sound(const std::string& name);
std::string voices_of(const std::string& spoken);
std::string music_of(const std::string& whose);

std::uint32_t checksum(std::span<const std::uint8_t> bytes);
std::string part_of(const std::string& name, int part);  // tiles of a level

}  // namespace engine::package
