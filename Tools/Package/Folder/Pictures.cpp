// Full pictures: a PNG of what is seen, and a JSON file that says how it is made of tiles
#include "Tools/Package/Folder/Files.hpp"
#include "Tools/Package/Folder/FolderAssets.hpp"
#include "Tools/Package/Folder/CutTiles.hpp"

#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <string_view>

namespace tools {

using namespace engine;
namespace {

struct Cell {
    int tile = 0;
    bool mirrored = false;
    bool upside_down = false;
};

// "12 13h 13hv": numbers of tiles, h: mirrored, v: upside down
std::vector<Cell> read_cells(const std::string& row) {
    std::vector<Cell> cells;
    const char* at = row.data();
    const char* const end = at + row.size();
    while (at != end) {
        Cell cell;
        const auto [behind, error] = std::from_chars(at, end, cell.tile);
        if (error != std::errc{}) throw std::runtime_error("expected the number of a tile");
        for (at = behind; at != end && *at != ' '; ++at) (*at == 'h' ? cell.mirrored : cell.upside_down) = true;
        if (at != end) ++at;
        cells.push_back(cell);
    }
    return cells;
}

}  // namespace

Picture FolderAssets::picture(const std::string& name) const {
    const IndexedImage image = read_png(place_of("pictures/" + name + ".png"));
    const Json layout = read_json(place_of("pictures/" + name + ".json"));
    const int first_palette = layout["first_palette"].whole();

    Picture picture{.width = image.width / tile_side, .height = image.height / tile_side, .tiles = {}, .map = {}, .colours = image.colours};
    picture.colours.resize(static_cast<std::size_t>(layout["colours"].whole()));
    int line = 0;
    for (const Json& row : layout["tiles"].list()) {
        const auto cells = read_cells(row.text());
        if (cells.size() != static_cast<std::size_t>(picture.width) || line >= picture.height)
            throw std::runtime_error(name + ": the picture and its map have different sizes");
        for (int column = 0; column < picture.width; ++column) {
            const Cell& cell = cells[static_cast<std::size_t>(column)];
            cut_tile(image, column * tile_side, line * tile_side, picture.tiles, cell.tile, cell.mirrored, cell.upside_down);
            const int palette = first_palette + (image.pixels[static_cast<std::size_t>((line * image.width + column) * tile_side)] >> 4);
            picture.map.push_back(static_cast<std::uint16_t>(cell.tile | (cell.mirrored ? 0x400 : 0) | (cell.upside_down ? 0x800 : 0) | palette << 12));
        }
        ++line;
    }
    if (const Json* unused = layout.find("unused"); unused != nullptr) {
        const IndexedImage more = read_png(place_of("pictures/" + name + ".unused.png"));
        int column = 0;
        for (const Json& tile : unused->list()) cut_tile(more, tile_side * column++, 0, picture.tiles, tile.whole());
    }
    return picture;
}

ByteTiles FolderAssets::byte_tiles(const std::string& name) const {
    IndexedImage image = read_png(place_of("pictures/" + name + ".png"));
    constexpr std::size_t used_colours = 16;  // readers may fill them up to 256
    ByteTiles result{.tiles = {}, .colours = std::move(image.colours)};
    result.colours.resize(used_colours);
    for (int left = 0; left < image.width; left += tile_side)
        for (int y = 0; y < tile_side; ++y) {
            const auto row = image.pixels.begin() + y * image.width + left;
            result.tiles.insert(result.tiles.end(), row, row + tile_side);
        }
    return result;
}

}  // namespace tools
