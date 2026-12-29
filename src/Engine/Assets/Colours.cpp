#include "Engine/Assets/Assets.hpp"

#include <charconv>
#include <stdexcept>

namespace engine {

std::vector<Colour> read_colours(const Json& list) {
    std::vector<Colour> colours;
    for (const Json& colour : list.list()) {
        const std::string& text = colour.text();
        unsigned value = 0;
        if (text.size() != 7 || text[0] != '#' || std::from_chars(text.data() + 1, text.data() + 7, value, 16).ptr != text.data() + 7)
            throw std::runtime_error("not a colour: " + text);
        colours.push_back(static_cast<Colour>((value >> 19 & 31) | (value >> 11 & 31) << 5 | (value >> 3 & 31) << 10));
    }
    return colours;
}

}  // namespace engine
