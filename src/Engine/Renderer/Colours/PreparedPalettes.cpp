#include "Engine/Renderer/Colours/PreparedPalettes.hpp"

#include <algorithm>
#include <utility>

namespace engine {

void PreparedPalettes::load_background(std::span<const Colour> colours, int first, When when) {
    std::ranges::copy(colours, prepared_.background_colours.begin() + first);
    if (when == When::now || when == When::only_now) shown_.load_colours(colours, first);
    if (when == When::now || when == When::next) prepared_.new_background_colours = true;
}

void PreparedPalettes::keep_shown_background(int first) {
    const auto shown = std::span(shown_.memory().colours).first(256).subspan(static_cast<std::size_t>(first));
    std::ranges::copy(shown, prepared_.background_colours.begin() + first);
}

void PreparedPalettes::load_sprites(std::span<const Colour> colours, int first, When when) {
    std::ranges::copy(colours, prepared_.sprite_colours.begin() + first);
    if (when != When::with_others) prepared_.new_sprite_colours = true;
}

void PreparedPalettes::swap_sprite_colours(int first, int other, int count) {
    for (int i = 0; i < count; ++i) std::swap(colour(first + i), colour(other + i));
    prepared_.new_sprite_colours = true;
}

}  // namespace engine
