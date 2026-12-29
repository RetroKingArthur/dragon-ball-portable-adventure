// Blocks of the levels' maps, and tiles that move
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

// "12/3 13h/3 13hv/4": number of the tile, h: mirrored, v: upside down, and the palette
void read_picture_cells(const std::string& row, std::vector<std::uint16_t>& cells) {
    const char* at = row.data();
    const char* const end = at + row.size();
    const auto number = [&] {
        int value = 0;
        const auto [behind, error] = std::from_chars(at, end, value);
        if (error != std::errc{}) throw std::runtime_error("expected a tile and its palette: " + row);
        at = behind;
        return value;
    };
    while (at != end) {
        int cell = number();
        for (; at != end && *at != '/'; ++at) cell |= *at == 'h' ? 0x400 : 0x800;
        if (at != end) ++at;
        cell |= number() << 12;
        if (at != end) ++at;
        cells.push_back(static_cast<std::uint16_t>(cell));
    }
}

std::vector<std::uint16_t> picture_cells(const Json* rows) {
    std::vector<std::uint16_t> cells;
    if (rows != nullptr)
        for (const Json& row : rows->list()) read_picture_cells(row.text(), cells);
    return cells;
}

std::vector<std::uint8_t> number_cells(const Json* rows) {
    std::vector<std::uint8_t> cells;
    if (rows != nullptr)
        for (const Json& row : rows->list())
            for (const Json& cell : row.list()) cells.push_back(static_cast<std::uint8_t>(cell.whole()));
    return cells;
}

std::vector<std::uint8_t> cut_all_tiles(const IndexedImage& image, int top, int height) {
    std::vector<std::uint8_t> tiles;
    int number = 0;
    for (int y = top; y < top + height; y += tile_side)
        for (int x = 0; x < image.width; x += tile_side) cut_tile(image, x, y, tiles, number++);
    return tiles;
}

}  // namespace

Json FolderAssets::level(const std::string& name) const { return read_json(folder_ / "levels" / (name + ".json")); }

std::shared_ptr<const Blocks<std::uint16_t>> FolderAssets::picture_blocks(const std::string& name) const {
    const Json file = read_json(folder_ / "levels/blocks" / (name + ".json"));
    return std::make_shared<Blocks<std::uint16_t>>(Blocks<std::uint16_t>{picture_cells(&file["cells"]), picture_cells(file.find("stray"))});
}

std::shared_ptr<const Blocks<std::uint8_t>> FolderAssets::ground_blocks(const std::string& name) const {
    const Json file = read_json(folder_ / "levels/blocks" / (name + ".json"));
    return std::make_shared<Blocks<std::uint8_t>>(Blocks<std::uint8_t>{number_cells(&file["cells"]), number_cells(file.find("stray"))});
}

std::vector<std::uint8_t> FolderAssets::level_tiles(const std::string& name, int part) const {
    const IndexedImage image = read_png(folder_ / "levels/tiles" / (name + "." + std::to_string(part + 1) + ".png"));
    return cut_all_tiles(image, 0, image.height);
}

TileCycle FolderAssets::moving_tiles(const std::string& name) const {
    const std::filesystem::path place = folder_ / "levels/moving" / name;
    const IndexedImage image = read_png(place.string() + ".png");
    const Json about = read_json(place.string() + ".json");
    TileCycle cycle{.first = about["to"].whole(), .steps = {}, .pictures = {}};
    for (const Json& steps : about["steps"].list()) {
        cycle.steps.push_back(steps.whole());
        cycle.pictures.push_back(cut_all_tiles(image, static_cast<int>(cycle.pictures.size()) * tile_side, tile_side));
    }
    return cycle;
}

}  // namespace tools
