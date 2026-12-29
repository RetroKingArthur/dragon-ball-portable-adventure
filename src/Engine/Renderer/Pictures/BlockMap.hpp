#pragma once
// A large map that is put together from blocks of 4 x 4 cells: which block is where, and what the blocks look like. A cell can be anything: a tile of a
// picture, or what the ground is like there.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace engine {

inline constexpr int block_side = 4;  // in cells
inline constexpr int block_cells = block_side * block_side;

template <class Cell>
struct Blocks {
    // Some maps name a block that does not exist. The original takes other data for it, and so do we.
    static constexpr int stray_number = 65535;

    std::vector<Cell> cells;
    std::vector<Cell> stray;

    Cell cell(int block, int column, int row) const {
        const std::vector<Cell>& from = block == stray_number ? stray : cells;
        const std::size_t at = static_cast<std::size_t>((block == stray_number ? 0 : block * block_cells) + row * block_side + column);
        return at < from.size() ? from[at] : Cell{};
    }
};

template <class Cell>
class BlockMap {
public:
    BlockMap() = default;
    // `fields`: the number of a block each. Without them the cells are one big picture, line by line.
    BlockMap(int width, int height, std::vector<std::uint16_t> fields, std::shared_ptr<const Blocks<Cell>> blocks)
        : width_(width), height_(height), fields_(std::move(fields)), blocks_(std::move(blocks)) {}

    bool empty() const { return blocks_ == nullptr; }
    bool is_one_picture() const { return !empty() && fields_.empty(); }
    int width() const { return width_; }  // in blocks
    int height() const { return height_; }

    int block(int x, int y) const { return has(x, y) ? fields_[place(x, y)] : 0; }
    void set_block(int x, int y, int block) {
        if (has(x, y)) fields_[place(x, y)] = static_cast<std::uint16_t>(block);
    }
    bool has_cell(int column, int row) const {
        if (empty() || column < 0 || row < 0) return false;
        if (!is_one_picture()) return has(column / block_side, row / block_side);
        return static_cast<std::size_t>(row * width_ * block_side + column) < blocks_->cells.size();
    }
    // Right of the map comes its next line, as in the original. Below it there is nothing.
    Cell cell(int column, int row) const {
        if (empty() || column < 0 || row < 0) return Cell{};
        if (!is_one_picture()) return blocks_->cell(block(column / block_side, row / block_side), column % block_side, row % block_side);
        const std::size_t at = static_cast<std::size_t>(row * width_ * block_side + column);
        return at < blocks_->cells.size() ? blocks_->cells[at] : Cell{};
    }

private:
    std::size_t place(int x, int y) const { return static_cast<std::size_t>(y * width_ + x); }
    bool has(int x, int y) const { return x >= 0 && y >= 0 && place(x, y) < fields_.size(); }

    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint16_t> fields_;
    std::shared_ptr<const Blocks<Cell>> blocks_;
};

}  // namespace engine
