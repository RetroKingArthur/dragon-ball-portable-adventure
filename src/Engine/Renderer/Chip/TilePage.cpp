#include "Engine/Renderer/Chip/TilePage.hpp"

#include "Engine/Renderer/Frame/TileRows.hpp"

#include <algorithm>
#include <bit>

namespace renderers::chip {
namespace {

using quick::four_bytes;

constexpr std::uint32_t nothing = 0xffffffff;  // no cell looks like this
constexpr unsigned mirrored = 0x400;
constexpr unsigned upside_down = 0x800;

TileDepth depth_of(const Background& background) { return background.kind == Background::Kind::turned ? TileDepth::all_colours : background.depth; }

// Four pixels of four bits, each into a byte of its own; those that are not empty also say which palette
std::uint32_t spread(std::uint32_t pixels, std::uint32_t palette) {
    std::uint32_t apart = (pixels | pixels << 8) & 0x00ff00ff;
    apart = (apart | apart << 4) & 0x0f0f0f0f;
    return apart | ((apart + 0x0f0f0f0f) & 0x10101010) * palette;
}

std::uint32_t turned_around(std::uint32_t word) { return word >> 24 | (word >> 8 & 0xff00) | (word << 8 & 0xff0000) | word << 24; }

std::uint32_t row_backwards(std::uint32_t pixels) {
    pixels = turned_around(pixels);
    return (pixels >> 4 & 0x0f0f0f0f) | (pixels << 4 & 0xf0f0f0f0);
}

}  // namespace

std::uint64_t SeenCells::some(int from, int count, int all) {
    const std::uint64_t mask = count >= all ? ~std::uint64_t{0} : (std::uint64_t{1} << count) - 1;
    if (all == 64) return std::rotl(mask, from & 63);
    const int back = from & (all - 1);
    const std::uint64_t moved = mask << back;
    return (moved | moved >> all) & ((std::uint64_t{1} << all) - 1);
}

void TilePage::update(Canvas& canvas, const Background& background, const SeenCells& seen) {
    const bool same = !drawn_.empty() && from_.tiles.data() == background.tiles.data() && from_.map.data() == background.map.data() && from_.width == background.width &&
                      from_.height == background.height && from_.kind == background.kind && has_border(from_) == has_border(background) && from_.depth == depth_of(background);
    if (!same) begin(canvas, background);
    const std::uint8_t* const map = background.map.data();
    for (std::uint64_t rows = seen.rows; rows != 0; rows &= rows - 1) {
        const int row = std::countr_zero(rows);
        if (row >= background.height) break;
        for (int part = 0; part < background.width; part += 32) {
            // The map lies in blocks of 32 x 32 cells, that of a turned one in simple rows
            const auto first = static_cast<std::size_t>(turned() ? row * background.width + part : ((row >> 5) * (background.width >> 5) + (part >> 5)) * 1024 + (row & 31) * 32);
            for (auto columns = static_cast<std::uint32_t>(seen.columns >> part); columns != 0; columns &= columns - 1) {
                const int column = std::countr_zero(columns);
                const std::size_t at = first + static_cast<std::size_t>(column);
                if (part + column >= background.width) break;
                unsigned cell = 0;
                if (turned())
                    cell = at < background.map.size() ? map[at] : 0;
                else if (2 * at + 1 < background.map.size())
                    cell = map[2 * at] | static_cast<unsigned>(map[2 * at + 1]) << 8;
                if (drawn_[at] == cell) continue;
                drawn_[at] = cell;
                draw_cell(part + column, row, cell);
            }
        }
    }
}

void TilePage::begin(Canvas& canvas, const Background& background) {
    from_ = background;
    from_.depth = depth_of(background);
    const int times = has_border(background) ? 2 : 1;
    const int width = background.width * 8 * times;
    const int height = background.height * 8 * times;
    border_x_ = has_border(background) ? background.width * 4 : 0;
    border_y_ = has_border(background) ? background.height * 4 : 0;
    const auto words = static_cast<std::size_t>(width * height / 4);
    if (pixels_.size() < words) {
        const auto room = canvas.memory(words * 4);
        pixels_ = {reinterpret_cast<std::uint32_t*>(room.data()), words};
    }
    drawn_.assign(static_cast<std::size_t>(background.width * background.height), nothing);
    if (has_border(background)) std::ranges::fill(pixels_, 0u);
    texture_ = {.pixels = reinterpret_cast<const std::uint8_t*>(pixels_.data()), .width = width, .height = height, .row = width, .depth = TileDepth::all_colours, .begins_again = !has_border(background)};
}

// Cells whose tile is another one now. Most pictures change none, so that costs time only where it has to.
void TilePage::notice_changes(const PictureMemory& memory) {
    if (drawn_.empty()) return;
    const std::size_t parts = size_of_tile() / PictureMemory::part;
    const auto first = static_cast<std::size_t>(from_.tiles.data() - memory.bytes.data()) / PictureMemory::part;
    const std::size_t tiles = turned() ? 256 : 1024;
    if (!memory.any_changed(first, first + tiles * parts)) return;
    for (std::uint32_t& cell : drawn_) {
        if (cell == nothing) continue;
        const std::size_t at = first + (cell & 0x3ff) * parts;
        if (memory.has_changed(at) || (parts == 2 && memory.has_changed(at + 1))) cell = nothing;
    }
}

void TilePage::draw_cell(int column, int row, unsigned cell) {
    // Two cells share a block of the texture: each has half of its rows
    const auto blocks_in_row = static_cast<std::size_t>(texture_.width / 16);
    column += border_x_ / 8;
    row += border_y_ / 8;
    std::uint32_t* to = pixels_.data() + (static_cast<std::size_t>(row) * blocks_in_row + static_cast<std::size_t>(column / 2)) * 32 + (column & 1) * 2;
    const bool all_colours = from_.depth == TileDepth::all_colours;
    const std::size_t size = size_of_tile();
    const std::size_t at = (turned() ? cell : cell & 0x3ff) * size;
    constexpr int next = 4;  // words to the next row of the block
    if (at + size > from_.tiles.size()) {
        for (int y = 0; y < 8; ++y, to += next) to[0] = to[1] = 0;
        return;
    }
    const std::uint8_t* tile = from_.tiles.data() + at;
    const bool back = !turned() && (cell & mirrored) != 0;
    const auto row_size = static_cast<std::ptrdiff_t>(size / 8);
    const std::ptrdiff_t step = !turned() && (cell & upside_down) != 0 ? -row_size : row_size;
    if (step < 0) tile += 7 * row_size;
    const std::uint32_t palette = cell >> 12;
    for (int y = 0; y < 8; ++y, to += next, tile += step) {
        if (all_colours) {
            const std::uint32_t left = four_bytes(tile);
            const std::uint32_t right = four_bytes(tile + 4);
            to[0] = back ? turned_around(right) : left;
            to[1] = back ? turned_around(left) : right;
        } else {
            const std::uint32_t pixels = back ? row_backwards(four_bytes(tile)) : four_bytes(tile);
            to[0] = spread(pixels & 0xffff, palette);
            to[1] = spread(pixels >> 16, palette);
        }
    }
}

}  // namespace renderers::chip
