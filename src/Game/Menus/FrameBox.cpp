#include "Game/Menus/FrameBox.hpp"

namespace game {
namespace {

constexpr int part_width = 24;
constexpr int part_height = 24;

}  // namespace

void FrameBox::begin() {
    for (std::size_t i = 0; i < parts_.size(); ++i) {
        SpriteLook part = layout_.sprite("parts", static_cast<int>(i));
        part.palette = look_.palette;
        part.order = look_.order;
        parts_[i] = room_->add(part);
    }
    room_ = nullptr;
}

bool FrameBox::step(const Input&) {
    const int x = x_ >> 8;
    int y = y_ >> 8;
    show_row(0, x, y);
    y += part_height;
    for (int row = 0; row < look_.rows; ++row) {
        show_row(3, x, y);
        y += part_height;
    }
    show_row(6, x, y);
    return true;
}

// Left end, the middle several times, right end
void FrameBox::show_row(std::size_t first, int x, int y) {
    sprites_.show(parts_[first], x, y);
    for (int i = 0; i < look_.columns; ++i) sprites_.show(parts_[first + 1], x += part_width, y);
    sprites_.show(parts_[first + 2], x + part_width, y);
}

}  // namespace game
