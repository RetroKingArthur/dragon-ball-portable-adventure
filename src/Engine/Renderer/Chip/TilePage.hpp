#pragma once
// A background as one texture. Only the cells that are seen are drawn into it, and only again when they or their tiles have changed.
#include "Engine/Renderer/Chip/Canvas.hpp"

#include <vector>

namespace renderers::chip {

// Which columns and rows of cells are needed, a bit for each
struct SeenCells {
    std::uint64_t columns = 0;
    std::uint64_t rows = 0;
    // `count` of them from this one on; of so many (32 or 64) there are, and after the last comes the first
    static std::uint64_t some(int from, int count, int all);
};

class TilePage {
public:
    static constexpr int most_cells = 64;  // in a row and in a column

    // Before every picture, also when the background is not in it
    void notice_changes(const PictureMemory& memory);
    void update(Canvas& canvas, const Background& background, const SeenCells& seen);
    const Texture& texture() const { return texture_; }
    // How far from the texture's corner the background begins. One that ends somewhere has a border of empty pixels.
    int border_x() const { return border_x_; }
    int border_y() const { return border_y_; }
    static bool has_border(const Background& background) { return background.kind == Background::Kind::turned && !background.repeats; }

private:
    void begin(Canvas& canvas, const Background& background);
    bool turned() const { return from_.kind == Background::Kind::turned; }
    std::size_t size_of_tile() const { return from_.depth == TileDepth::all_colours ? 64 : 32; }
    void draw_cell(int column, int row, unsigned cell);

    Background from_;  // what the page shows now
    Texture texture_;
    int border_x_ = 0;
    int border_y_ = 0;
    std::span<std::uint32_t> pixels_;
    std::vector<std::uint32_t> drawn_;  // what each cell showed when it was drawn, in the order of the map
};

}  // namespace renderers::chip
