#include "Game/Network/Pages/AddressPage.hpp"

#include "Game/Network/Pages/MessagePage.hpp"
#include "Game/Network/Pages/WaitPage.hpp"

namespace game {
namespace {

constexpr int columns = 4;
constexpr int rows = 4;
constexpr char takes_back = '\b';
constexpr char joins = '\n';
// The two words on the right are two rows high
constexpr std::array<std::string_view, rows> keys{"123\b", "456\b", "789\n", ".0:\n"};
constexpr std::array<int, columns> column_x{60, 84, 108, 142};
constexpr int first_y = 78;
constexpr int distance = 14;

constexpr char key_at(int column, int row) { return keys[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)]; }
constexpr int upper_row(int column, int row) { return column == columns - 1 ? row / 2 * 2 : row; }

}  // namespace

bool AddressPage::add(char letter) {
    const bool fits = letter == takes_back ? address_.take_back() : address_.add(letter);
    sound(fits ? menu_sound::choose : menu_sound::back);
    if (!fits) return false;
    is_unfinished_ = false;
    return true;
}

bool AddressPage::take_typed() {
    bool changed = false;
    for (const char letter : network_.typed())
        if (letter == takes_back || letter == '.' || letter == ':' || (letter >= '0' && letter <= '9')) changed |= add(letter);
    return changed;
}

bool AddressPage::move(const Input& input) {
    const int height = column_ == columns - 1 ? 2 : 1;
    const int before = column_ * rows + row_;
    if (input.repeated.has(Action::left)) column_ = step_round(column_, -1, columns);
    if (input.repeated.has(Action::right)) column_ = step_round(column_, 1, columns);
    if (input.repeated.has(Action::up)) row_ = step_round(upper_row(column_, row_), -height, rows);
    if (input.repeated.has(Action::down)) row_ = step_round(upper_row(column_, row_), height, rows);
    if (before == column_ * rows + row_) return false;
    sound(menu_sound::move);
    return true;
}

NetworkPage::Next AddressPage::join() {
    if (address_.is_complete() && network_.join(address_.text())) {
        sound(menu_sound::choose);
        return go_to(std::make_unique<WaitPage>(tools_, plan_));
    }
    sound(menu_sound::back);
    is_unfinished_ = true;
    return look_different();
}

NetworkPage::Next AddressPage::step(const Input& input) {
    if (network_.state() != NetworkPlay::State::searches) return go_to(std::make_unique<MessagePage>(tools_));
    bool changed = take_typed();
    if (input.pressed.has(Action::back)) return go_back();
    if (input.pressed.has(Action::pause)) return join();
    if (input.pressed.has(Action::confirm)) {
        const char key = key_at(column_, row_);
        if (key == joins) return join();
        changed |= add(key);
    }
    changed |= move(input);
    return changed ? look_different() : stay();
}

void AddressPage::write(MenuPanel& panel) const {
    constexpr int address_y = 58;
    constexpr int message_y = 135;
    using Look = MenuPanel::Look;
    if (address_.text().empty())
        write_in_middle(panel, word("ADDRESS OF THE OTHER"), address_y);
    else
        write_in_middle(panel, address_.text(), address_y, Look::chosen);
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column) {
            if (upper_row(column, row) != row) continue;
            const char key = key_at(column, row);
            const std::string text = key == takes_back ? word("DELETE") : key == joins ? word("JOIN") : std::string(1, key);
            const bool is_chosen = column == column_ && row == upper_row(column_, row_);
            panel.write(text, column_x[static_cast<std::size_t>(column)], first_y + row * distance, is_chosen ? Look::chosen : Look::other);
        }
    if (is_unfinished_) write_in_middle(panel, word("FOUR NUMBERS WITH DOTS"), message_y);
}

MenuPlace AddressPage::ball() const {
    constexpr int before = 12;
    constexpr int middle_of_letters = 3;
    return {column_x[static_cast<std::size_t>(column_)] - before, first_y + upper_row(column_, row_) * distance + middle_of_letters};
}

}  // namespace game
