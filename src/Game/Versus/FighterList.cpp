#include "Game/Versus/FighterList.hpp"

namespace game {
namespace {

constexpr std::size_t columns = 2;
constexpr std::size_t rows = FighterLook::count / columns;
constexpr std::size_t always_shown = 6;  // the last two are a secret until they are found
constexpr int without_last_row = 24;     // then everything is lower by so much

}  // namespace

FighterList::FighterList(const ScreenTools& tools, Cursors cursors, const std::array<UnlockedInFights, 2>& unlocked)
    : tools_(tools), sprites_(tools), layout_(tools.assets, "fighter-choice"), kind_(cursors), unlocked_(unlocked) {}

void FighterList::load(int part) {
    constexpr std::size_t in_first_part = 5;
    const std::size_t from = part == 0 ? 0 : in_first_part;
    const std::size_t to = part == 0 ? in_first_part : pictures_.size();
    for (std::size_t i = from; i < to; ++i) {
        const SpriteLook& own = layout_.sprite("fighters", static_cast<int>(i));
        SpriteLook look = is_unlocked(i) ? own : layout_.sprite("locked");
        look.tiles = own.tiles;
        pictures_[i] = sprites_.add(look);
    }
    if (part == 0) return;
    frame_ = sprites_.add(layout_.sprite("frame"));
    sprites_.add_all(more_frames_, layout_, "more_fighters");
    cursors_[0] = sprites_.add(layout_.sprite("cursors", 0));
    cursors_[1] = sprites_.add(kind_ == Cursors::with_computer ? layout_.sprite("computer_cursor") : layout_.sprite("cursors", 1));
}

void FighterList::load_colours() { tools_.palettes.load_sprites(layout_.colours("sprites"), 0); }

void FighterList::load_colours(int palette) {
    constexpr std::size_t size = 16;
    const auto first = static_cast<std::size_t>(palette) * size;
    tools_.palettes.load_sprites(std::span(layout_.colours("sprites")).subspan(first, size), static_cast<int>(first));
}

// Round and round, past those who are locked
std::size_t FighterList::next(std::size_t from, Direction direction, std::size_t side) const {
    std::size_t column = from % columns;
    std::size_t row = from / columns;
    do {
        switch (direction) {
        case Direction::up: row = (row + rows - 1) % rows; break;
        case Direction::down: row = (row + 1) % rows; break;
        case Direction::left:
        case Direction::right: column = (column + 1) % columns; break;
        }
    } while (!unlocked_[side].has(row * columns + column));
    return row * columns + column;
}

void FighterList::draw(const std::array<Contestant, 2>& contestants) {
    constexpr int locked_shift = 14;
    constexpr int cursor_shift = -2;
    constexpr int frame_x = 88;
    constexpr int frame_y = 8;
    constexpr int more_y = 85;
    constexpr std::array<int, 2> more_x{1, 24};
    const int lower = is_unlocked(6) || is_unlocked(7) ? 0 : without_last_row;
    const auto place = [&](std::size_t fighter) { return layout_.place("fighters", static_cast<int>(fighter)); };

    for (std::size_t i = 0; i < pictures_.size(); ++i) {
        if (i >= always_shown && !is_unlocked(i)) continue;
        const int shift = is_unlocked(i) ? 0 : locked_shift;
        sprites_.show(pictures_[i], place(i).x - static_cast<int>(i % columns) + shift, place(i).y + shift + lower);
    }
    for (std::size_t i = 0; i < (kind_ == Cursors::one ? 1u : 2u); ++i) {
        const MenuPlace at = place(contestants[i].fighter);
        sprites_.show(cursors_[i], at.x + cursor_shift, at.y + cursor_shift + lower);
    }
    sprites_.show(frame_, frame_x, frame_y + lower);
    for (std::size_t i = 0; i < more_frames_.size(); ++i)
        if (is_unlocked(always_shown + i)) sprites_.show(more_frames_[i], frame_x + more_x[i], frame_y + lower + more_y);
}

}  // namespace game
