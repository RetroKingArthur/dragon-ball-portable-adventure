#include "Engine/Renderer/Display/WaitingMaps.hpp"

namespace engine {

void WaitingMaps::copy(const ScreenSetup& setup, ShownPicture& shown) {
    for (const Map& map : maps_) {
        const ScreenSetup::Background& background = setup.backgrounds[static_cast<std::size_t>(map.background)];
        const bool turned = setup.turns(map.background);
        const auto row_on_screen = static_cast<std::uint32_t>(turned ? background.turned_side() : 64);
        const std::uint32_t row = map.width * (turned ? 1 : 2);
        const bool two_maps = !turned && background.wide && row > row_on_screen;
        const std::span<const std::uint8_t> bytes{map.bytes};
        std::uint32_t to = map.to;
        for (std::size_t at = 0; at + row <= bytes.size(); at += row, to += row_on_screen) {
            shown.load(bytes.subspan(at, two_maps ? row_on_screen : row), to);
            if (two_maps) shown.load(bytes.subspan(at + row_on_screen, row - row_on_screen), to + ScreenMemory::map_size);
        }
    }
    forget();
}

}  // namespace engine
