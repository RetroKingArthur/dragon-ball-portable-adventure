#include "Backends/Renderer/Software/LayerLine.hpp"
#include "Engine/Renderer/Frame/TileRows.hpp"

#include <algorithm>
#include <cstdlib>

namespace renderers::quick {
namespace {

// The row of cells that a line of the screen lies in
class CellRow {
public:
    CellRow(const Background& background, int y) : map_(background.map), wide_(background.width == 64), in_y_(y & 7) {
        const int row = y >> 3;
        first_ = static_cast<std::size_t>(((row >> 5) * (background.width >> 5) * 1024 + (row & 31) * 32) * 2);
    }
    unsigned cell(int column) const {
        const std::size_t at = first_ + static_cast<std::size_t>((column & 31) * 2) + (wide_ && (column & 32) != 0 ? 2048 : 0);
        return at + 1 < map_.size() ? map_[at] | static_cast<unsigned>(map_[at + 1]) << 8 : 0;
    }
    std::size_t row_in(unsigned cell) const { return static_cast<std::size_t>((cell & 0x800) != 0 ? 7 - in_y_ : in_y_); }

private:
    std::span<const std::uint8_t> map_;
    bool wide_;
    int in_y_;
    std::size_t first_;
};

template <class Pixel, TileDepth depth>
void paint_cells(const Background& background, unsigned number, int y, Range range, LayerLine<Pixel>& out) {
    using Row = TileRow<depth>;
    const CellRow cells(background, (y + background.scroll_y) & (background.height * 8 - 1));
    const int columns = background.width - 1;
    int place = range.from + background.scroll_x;
    for (int x = range.from; x < range.to;) {
        const int first = place & 7;
        const int count = std::min(8 - first, range.to - x);
        const unsigned cell = cells.cell(place >> 3 & columns);
        const Row row(background.tiles, (cell & 0x3ff) * Row::tile_size + cells.row_in(cell) * Row::size);
        if (!row.empty()) {
            const unsigned code = code_of(number, depth == TileDepth::all_colours ? 0 : (cell >> 12) * 16);
            const auto put = [&](int in_x, unsigned pixel) { paint(out[static_cast<std::size_t>(x + in_x - first)], code + pixel); };
            if (count == 8)
                row.for_all((cell & 0x400) != 0, put);
            else
                row.for_some((cell & 0x400) != 0, first, first + count, put);
        }
        x += count;
        place += count;
    }
}

// Not turned at all, or only mirrored: whole rows of tiles
template <class Pixel>
void paint_straight(const Background& background, unsigned number, Range range, LayerLine<Pixel>& out) {
    using Row = TileRow<TileDepth::all_colours>;
    const bool mirrored = background.turn.step_x < 0;
    const int side_x = background.width * 8;
    const int side_y = background.height * 8;
    int y = background.turn.y >> 8;
    if (background.repeats)
        y &= side_y - 1;
    else if (y < 0 || y >= side_y)
        return;
    const unsigned code = code_of(number, 0);
    // In the map the place goes forward; on the screen a mirrored one goes from the right to the left
    const int start = background.turn.x >> 8;
    int from = mirrored ? start - (range.to - 1) : start + range.from;
    int to = from + range.to - range.from;
    int x = mirrored ? start - from : from - start;
    const int forward = mirrored ? -1 : 1;
    if (!background.repeats) {
        x += forward * (std::max(from, 0) - from);
        from = std::max(from, 0);
        to = std::min(to, side_x);
    }
    const std::size_t map_row = static_cast<std::size_t>(y >> 3) * static_cast<std::size_t>(background.width);
    while (from < to) {
        const int first = from & 7;
        const int count = std::min(8 - first, to - from);
        const std::size_t at = map_row + static_cast<std::size_t>((from & (side_x - 1)) >> 3);
        const std::size_t tile = at < background.map.size() ? background.map[at] : 0;
        const Row row(background.tiles, tile * Row::tile_size + static_cast<std::size_t>(y & 7) * Row::size);
        if (count == 8)
            row.for_all(mirrored, [&](int in_x, unsigned pixel) { paint(out[static_cast<std::size_t>(mirrored ? x - 7 + in_x : x + in_x)], code + pixel); });
        else
            row.for_some(false, first, first + count, [&](int in_x, unsigned pixel) { paint(out[static_cast<std::size_t>(x + forward * (in_x - first))], code + pixel); });
        from += count;
        x += forward * count;
    }
}

template <class Pixel>
void paint_turned(const Background& background, unsigned number, Range range, LayerLine<Pixel>& out) {
    const auto size_x = static_cast<unsigned>(background.width * 8);
    const auto size_y = static_cast<unsigned>(background.height * 8);
    int place_x = background.turn.x + range.from * background.turn.step_x;
    int place_y = background.turn.y + range.from * background.turn.step_y;
    const unsigned code = code_of(number, 0);
    for (int i = range.from; i < range.to; ++i, place_x += background.turn.step_x, place_y += background.turn.step_y) {
        auto x = static_cast<unsigned>(place_x >> 8);
        auto y = static_cast<unsigned>(place_y >> 8);
        if (background.repeats) {
            x &= size_x - 1;
            y &= size_y - 1;
        } else if (x >= size_x || y >= size_y) {
            continue;
        }
        const std::size_t at = (y >> 3) * static_cast<unsigned>(background.width) + (x >> 3);
        const std::size_t tile = at < background.map.size() ? background.map[at] : 0;
        const std::size_t pixel_at = tile * 64 + (y & 7) * 8 + (x & 7);
        const unsigned pixel = pixel_at < background.tiles.size() ? background.tiles[pixel_at] : 0;
        if (pixel != 0) paint(out[static_cast<std::size_t>(i)], code + pixel);
    }
}

}  // namespace

template <class Pixel>
void paint_background(const Background& background, unsigned number, int y, Range range, LayerLine<Pixel>& out) {
    if (background.kind == Background::Kind::turned && background.turn.step_y == 0 && std::abs(background.turn.step_x) == 256)
        paint_straight(background, number, range, out);
    else if (background.kind == Background::Kind::turned)
        paint_turned(background, number, range, out);
    else if (background.depth == TileDepth::all_colours)
        paint_cells<Pixel, TileDepth::all_colours>(background, number, y, range, out);
    else
        paint_cells<Pixel, TileDepth::sixteen_colours>(background, number, y, range, out);
}

template void paint_background(const Background&, unsigned, int, Range, LayerLine<Front>&);
template void paint_background(const Background&, unsigned, int, Range, LayerLine<FrontAndBehind>&);

}  // namespace renderers::quick
