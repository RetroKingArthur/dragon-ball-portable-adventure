#include "Tools/Package/Formats/PngReader.hpp"

#include <SDL3/SDL.h>

#include <memory>
#include <stdexcept>

namespace tools {

IndexedImage read_png(const std::filesystem::path& file) {
    const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(SDL_LoadPNG(file.string().c_str()), SDL_DestroySurface);
    if (!surface) throw std::runtime_error("cannot read " + file.string() + ": " + SDL_GetError());
    const SDL_Palette* const palette = SDL_GetSurfacePalette(surface.get());
    if (surface->format != SDL_PIXELFORMAT_INDEX8 || palette == nullptr) throw std::runtime_error(file.string() + " has no palette");

    IndexedImage image{.width = surface->w, .height = surface->h, .pixels = {}, .colours = {}};
    for (int y = 0; y < surface->h; ++y) {
        const auto* const row = static_cast<const std::uint8_t*>(surface->pixels) + y * surface->pitch;
        image.pixels.insert(image.pixels.end(), row, row + surface->w);
    }
    for (int i = 0; i < palette->ncolors; ++i) {
        const SDL_Color& colour = palette->colors[i];
        image.colours.push_back(static_cast<engine::Colour>(colour.r >> 3 | colour.g >> 3 << 5 | colour.b >> 3 << 10));
    }
    return image;
}

}  // namespace tools
