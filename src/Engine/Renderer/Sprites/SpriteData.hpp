#pragma once
// All figures of the game. Each is loaded when it is needed for the first time, and stays.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Sprites/SpriteSheet.hpp"

#include <memory>
#include <span>
#include <string>

namespace engine {

class Assets;

// An animation comes in variants: other directions, other movements
struct AnimationName {
    std::uint16_t number = 0;
    std::uint8_t variant = 0;
    bool operator==(const AnimationName&) const = default;
};

class SpriteData {
public:
    explicit SpriteData(const Assets& assets);

    // What these return stays where it is
    const SpriteSheet::Script& script(AnimationName animation) const;
    const Frame& frame(int animation, std::uint32_t number) const { return sheet(animation).frames.at(number); }
    std::span<const std::uint8_t> drawing(int animation, int number) const { return sheet(animation).drawings.at(static_cast<std::size_t>(number)); }
    std::span<const Colour> colours(int row) const { return colours_.at(static_cast<std::size_t>(row)); }
    // What it shows first
    struct Look {
        int drawing = 0;
        std::uint32_t frame = 0;
    };
    Look first_look(AnimationName animation) const;
    // To paint over it: whoever shows it from now on gets it like that
    std::span<std::uint8_t> drawing_to_change(int animation, int number);

    // The assets speak another language: what looks different in it is forgotten, and loaded again when it is needed
    void load_again();

private:
    struct Entry {
        std::string sheet;
        std::shared_ptr<SpriteSheet> loaded;  // several animations can have the same
    };
    SpriteSheet& sheet(int animation) const;

    const Assets& assets_;
    mutable std::vector<Entry> animations_;
    std::vector<std::vector<Colour>> colours_;
};

}  // namespace engine
