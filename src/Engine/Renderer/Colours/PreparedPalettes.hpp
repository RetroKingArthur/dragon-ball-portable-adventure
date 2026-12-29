#pragma once
// The colours as the picture of the next step has them.
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Display/ScreenSetup.hpp"
#include "Engine/Renderer/Display/ShownPicture.hpp"

namespace engine {

class PreparedPalettes final : public Palettes {
public:
    PreparedPalettes(PreparedPicture& prepared, ShownPicture& shown) : prepared_(prepared), shown_(shown) {}

    using Palettes::load_background;
    using Palettes::load_sprites;
    void load_background(std::span<const Colour> colours, int first, When when) override;
    void keep_shown_background(int first) override;
    void show_backdrop(Colour colour) override { shown_.memory().colours.front() = colour; }
    void load_sprites(std::span<const Colour> colours, int first, When when) override;
    Colour sprite_colour(int number) const override { return colour(number); }
    void swap_sprite_colours(int first, int other, int count) override;

private:
    Colour& colour(int number) const { return prepared_.sprite_colours[static_cast<std::size_t>(number)]; }

    PreparedPicture& prepared_;
    ShownPicture& shown_;
};

}  // namespace engine
