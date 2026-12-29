#pragma once
// Plays the animations of sprites.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Engine/Renderer/Sprites/TileCopies.hpp"

#include <span>
#include <vector>

namespace engine {

class Animator {
public:
    Animator(const SpriteData& data, TileCopies& copies, Palettes& palettes) : data_(data), copies_(copies), palettes_(palettes) {}

    // One step. False when the animation is at its end. `boxes`: where the frames put their boxes
    bool step(Sprite& sprite, std::span<SpriteBox> boxes = {});
    // Tiles that no animation has, for a sprite that keeps its tiles. They have to stay where they are until the picture of the next step
    void load_tiles(std::span<const std::uint8_t> tiles, std::uint32_t place) { copies_.add({tiles, place}); }
    // Starts the animation and goes on by so many steps at once
    bool start_at(Sprite& sprite, int steps, std::span<SpriteBox> boxes = {});

private:
    struct Running {
        Sprite& sprite;
        const SpriteSheet::Script& script;
        std::span<SpriteBox> boxes;
        std::vector<TileCopies::Copy> tiles;  // that it has asked for
        int jumped_back = 0;                    // commands that did it

        std::int32_t word(std::size_t from_here) const { return script.at(sprite.position + from_here); }
    };

    static void rewind(Sprite& sprite);
    // The commands up to the next frame. False when the script has ended.
    bool run_commands(Running& running);
    void load_colours(Running& running) const;
    static void set_box(Running& running);
    static void show_frame(Running& running);

    const SpriteData& data_;
    TileCopies& copies_;
    Palettes& palettes_;
};

}  // namespace engine
