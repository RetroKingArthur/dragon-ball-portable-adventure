#pragma once
// Lines to choose from on a panel. When there are more than fit, the list moves with the cursor, and small arrows say where more of them are.
#include "Game/Input.hpp"
#include "Game/Menus/MenuPanel.hpp"

#include <string>
#include <vector>

namespace game {

class LineList {
public:
    struct Line {
        std::string text;
        std::string value;
    };
    struct Form {
        int first_y;
        int distance;
        std::size_t seen;  // at most so many
        int value_x;       // further right behind a long text, further left when it would not end at value_end
        int value_end;
    };

    // The cursor stays where it is, as long as there is a line
    void take(std::vector<Line> lines, const Form& form);
    void choose(std::size_t line);
    std::size_t chosen() const { return cursor_; }
    bool empty() const { return lines_.empty(); }

    // Up and down, round and round. True when the cursor has moved
    bool move(const Input& input);
    void write(MenuPanel& panel) const;
    int middle_of_chosen() const;  // y

    static constexpr int text_x = 54;

private:
    int y_of(std::size_t line) const { return form_.first_y + static_cast<int>(line - first_) * form_.distance; }
    std::size_t end() const { return std::min(lines_.size(), first_ + form_.seen); }

    std::vector<Line> lines_;
    Form form_{};
    std::size_t cursor_ = 0;
    std::size_t first_ = 0;  // that is seen
};

}  // namespace game
