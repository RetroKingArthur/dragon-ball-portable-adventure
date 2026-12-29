#include "Game/Versus/HealthPanel.hpp"

namespace game {

void HealthPanel::begin() {
    title_ = sprites_.add(layout_.sprite("title"));
    sprites_.add_all(arrows_, layout_, "arrows");
    sprites_.add_all(marks_, layout_, "marks");
    word_ = sprites_.add(layout_.sprite("word"));
    arrows_[1].mirrored = true;
}

bool HealthPanel::step(const Input&) {
    if (is_ready_ && contestant_.chooses_health) draw();
    is_ready_ = true;
    return true;
}

void HealthPanel::draw() {
    constexpr int marks_y = 90;
    constexpr int mark_width = 8;
    constexpr int empty = 5;  // a palette
    sprites_.show(title_, left_ + 8, 68);
    sprites_.show(arrows_[0], left_ + 24, marks_y);
    sprites_.show(arrows_[1], left_ + 64, marks_y);
    sprites_.show(word_, left_ + 42, 79);
    for (int i = 0; i < most; ++i) {
        engine::Sprite& mark = marks_[static_cast<std::size_t>(i)];
        mark.palette = i < contestant_.health ? layout_.sprite("marks").palette : empty;
        sprites_.show(mark, left_ + 32 + i * mark_width, marks_y);
    }
}

}  // namespace game
