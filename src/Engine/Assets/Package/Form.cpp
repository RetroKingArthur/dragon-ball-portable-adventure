#include "Engine/Assets/Package/Form.hpp"

#include <algorithm>

namespace engine::package {

// Adler-32
std::uint32_t checksum(std::span<const std::uint8_t> bytes) {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    while (!bytes.empty()) {
        constexpr std::size_t before_overflow = 5552;
        const auto part = bytes.first(std::min(before_overflow, bytes.size()));
        for (const std::uint8_t byte : part) b += a += byte;
        a %= 65521;
        b %= 65521;
        bytes = bytes.subspan(part.size());
    }
    return b << 16 | a;
}

std::string own_name(const std::string& language, const std::string& name) { return language + ':' + name; }
bool is_shared(const std::string& name) { return name.find(':') == std::string::npos; }
bool is_sound(const std::string& name) { return name == sounds_name || name.starts_with(voices_of({})) || name.starts_with(music_of({})); }
std::string voices_of(const std::string& spoken) { return "voices/" + spoken; }
std::string music_of(const std::string& whose) { return "music/" + whose; }

std::string part_of(const std::string& name, int part) { return "level-tiles/" + name + "/" + std::to_string(part); }

}  // namespace engine::package
