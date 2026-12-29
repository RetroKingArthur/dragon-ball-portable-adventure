#pragma once
// Room and colours for the pictures of the things in a level. Things with the same animation can share both.
#include "Engine/Renderer/Sprites/Animator.hpp"
#include "Engine/Renderer/Sprites/SpriteRoom.hpp"
#include "Game/Things/ThingState.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace game {

// Which colours a thing has: the same as others with its animation, some of its own, or those of all others that then stay until the level ends
enum class Colours : std::uint8_t { shared, own, kept };

class ThingPictures {
public:
    ThingPictures(engine::Animator& animator, engine::Palettes& palettes, engine::SpriteRoom& room) : animator_(animator), colours_(palettes), room_(room) {}

    // The first palettes belong to the player and to what is always there
    void begin(int palettes_in_use);
    // Gives the shared tiles back
    void end();

    // Where the tiles of dust, hits and the like are; there is always room for them
    static constexpr int tiles_always_there = 0x180;
    // The tiles and colours of all that, and the colours of a few things that have no others
    void load_what_is_always_there();
    // Sets up its sprite. False if there is no room for its tiles.
    bool give(ThingState& thing, int tiles, engine::AnimationName animation, Colours colours);
    void take_back(const ThingState& thing);

    // For somebody who shows more than its own picture
    std::uint32_t shared_tiles(int count, engine::AnimationName animation);
    int palette_for(engine::AnimationName animation, Colours colours);
    void give_colours_back(int palette);

    void load_colours(engine::AnimationName animation, int palette);
    // Only so many, the others stay
    void load_first_colours(engine::AnimationName animation, int palette, int count);
    // How much is added to each part of a colour, from 0 to 31 or below zero, and how much of that, in 1/256
    struct Tint {
        int red = 0;
        int green = 0;
        int blue = 0;
        int strength = 0;
    };
    void tint_colours(int palette, const Tint& tint);
    // Remembers what a palette has now
    void keep_colours(int palette, int number);
    void load_kept_colours(int number, int palette);

    // See ColourFlicker
    struct Flickers {
        bool runs = false;
        bool has_to_end = false;
    };
    void forget_flickers() { flickers_ = {}; }
    Flickers& flickers(int palette) { return flickers_[static_cast<std::size_t>(palette)]; }

private:
    struct Palette {
        int users = 0;
        int animation = 0;
        Colours colours = Colours::shared;
    };
    struct Tiles {
        std::uint32_t place = 0;
        int animation = 0;
    };

    int find(int animation, Colours colours);

    engine::Animator& animator_;
    engine::Palettes& colours_;
    engine::SpriteRoom& room_;
    int first_ = 0;
    std::vector<Palette> palettes_;  // from the first free one on
    std::vector<Tiles> tiles_;
    std::array<std::array<engine::Colour, 16>, 16> kept_{};
    std::array<Flickers, 16> flickers_{};
};

}  // namespace game
