#include "Game/Menus/LineList.hpp"

#include "Game/Menus/MenuSprites.hpp"

#include <algorithm>

namespace game {

void LineList::take(std::vector<Line> lines, const Form& form) {
    lines_ = std::move(lines);
    form_ = form;
    choose(cursor_);
}

void LineList::choose(std::size_t line) {
    cursor_ = std::min(line, lines_.empty() ? 0 : lines_.size() - 1);
    // No more movement than needed, and no empty place at the end
    const std::size_t last_first = lines_.size() - std::min(lines_.size(), form_.seen);
    const std::size_t lowest = cursor_ < form_.seen ? 0 : cursor_ - form_.seen + 1;
    first_ = std::min({std::max(first_, lowest), cursor_, last_first});
}

bool LineList::move(const Input& input) {
    const bool up = input.repeated.has(Action::up);
    if (lines_.empty() || (!up && !input.repeated.has(Action::down))) return false;
    choose(static_cast<std::size_t>(step_round(static_cast<int>(cursor_), up ? -1 : 1, static_cast<int>(lines_.size()))));
    return true;
}

void LineList::write(MenuPanel& panel) const {
    for (std::size_t i = first_; i < end(); ++i) {
        const auto look = i == cursor_ ? MenuPanel::Look::chosen : MenuPanel::Look::other;
        const auto& [text, value] = lines_[i];
        panel.write(text, text_x, y_of(i), look);
        if (value.empty()) continue;
        constexpr int between = 7;
        const int after_text = text_x + panel.width_of(text) + between;
        panel.write(value, std::min(std::max(form_.value_x, after_text), form_.value_end - panel.width_of(value)), y_of(i), look);
    }
    constexpr int above = 7, below = 11;  // from the first and the last line
    if (first_ > 0) panel.draw_arrow(MenuPanel::Way::up, form_.first_y - above);
    if (end() < lines_.size()) panel.draw_arrow(MenuPanel::Way::down, y_of(end() - 1) + below);
}

int LineList::middle_of_chosen() const {
    constexpr int middle_of_letters = 3;
    return y_of(cursor_) + middle_of_letters;
}

}  // namespace game
