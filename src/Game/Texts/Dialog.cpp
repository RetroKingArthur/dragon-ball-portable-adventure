#include "Game/Texts/Dialog.hpp"

#include <algorithm>

namespace game {
namespace {

using Command = TextCommand;

bool is(int code, Command command) { return code == static_cast<int>(command); }

std::int16_t sum(int a, int b) { return static_cast<std::int16_t>(a + b); }

constexpr int line_height = 16;

}  // namespace

int Texts::code(const Dialog& dialog, int number) { return dialog.text->at(static_cast<std::size_t>(number)); }

bool Texts::step(Dialog& dialog, const Input& input) {
    const Next next = look(dialog, input);
    if (next != Next::code) return next == Next::end;
    dialog.timer = input.held.has(Action::confirm) ? dialog.delay : dialog.timer + 2;
    if (dialog.timer < dialog.delay) return false;
    dialog.timer -= dialog.delay;
    const int now = code(dialog, dialog.next);
    dialog.next = (dialog.next + 1) & 0xff;
    if (!is(now, Command::delay)) dialog.delay = Dialog::slow;
    if (books_.is_letter(now))
        add_letter(dialog, now);
    else
        obey(dialog, now);
    return false;
}

// The last code can be one that waits for the button
Texts::Next Texts::look(Dialog& dialog, const Input& input) {
    dialog.waiting = false;
    const int last = dialog.next == 0 ? 0 : code(dialog, dialog.next - 1);
    if (!is(last, Command::new_page) && !is(last, Command::end)) {
        if (dialog.next != 0) dialog.last_code = last;
        return Next::code;
    }
    dialog.waiting = !input.pressed.has(Action::confirm) || dialog.last_code != last;
    dialog.last_code = last;
    if (dialog.waiting) return Next::wait;
    if (dialog.sound) sound_.start(100);
    if (is(last, Command::end)) return Next::end;
    next_page(dialog);
    return Next::code;
}

void Texts::next_page(Dialog& dialog) const {
    dialog.timer = dialog.delay - 2;
    dialog.page_start = dialog.next;
    dialog.line_shift = 0;
    dialog.pen = dialog.corner;
    dialog.next_tiles = dialog.first_tiles;
}

void Texts::add_letter(Dialog& dialog, int number) const {
    constexpr int slide_steps = 4;
    constexpr std::uint32_t tiles_for_each = 128;
    const Letter& letter = books_.letter(number);
    if (dialog.pen.x != Dialog::usual_corner.x) dialog.pen.x = sum(dialog.pen.x, letter.before);
    dialog.last_letter = {dialog.pen.x, sum(dialog.pen.y, dialog.line_shift)};
    dialog.pen.x = sum(dialog.pen.x, letter.width);
    dialog.next_tiles += tiles_for_each;
    dialog.slide_time = slide_steps;
    dialog.letters = (dialog.letters + 1) & 0xff;
}

void Texts::obey(Dialog& dialog, int command) const {
    const auto value = [&] {
        const int read = code(dialog, dialog.next);
        dialog.next = (dialog.next + 1) & 0xff;
        return read;
    };
    dialog.timer += dialog.delay - 2;
    switch (static_cast<Command>(command)) {
    case Command::space:
        dialog.pen.x = sum(dialog.pen.x, value());
        break;
    case Command::delay:
        dialog.delay = std::max(value(), 2);
        dialog.timer = 0;
        break;
    case Command::new_line:
        dialog.pen = {dialog.corner.x, sum(dialog.pen.y, line_height)};
        break;
    case Command::new_page:
        dialog.next_tiles = dialog.first_tiles;
        break;
    case Command::down:
        dialog.line_shift = static_cast<std::int8_t>(value());
        break;
    case Command::value:
        dialog.value = value();
        break;
    case Command::slide_none:
    case Command::slide_from_above:
    case Command::slide_from_below:
    case Command::slide_from_left:
        dialog.slide = static_cast<Dialog::Slide>(command - static_cast<int>(Command::slide_none));
        break;
    default:
        break;
    }
}

void Texts::draw(Dialog& dialog) {
    if (dialog.letters == 0) return;
    draw_page(dialog);
    if (dialog.slide_time == 0) return;
    // The last letter is there twice while it moves
    --dialog.slide_time;
    engine::Sprite& letter = dialog.letter;
    switch (dialog.slide) {
    case Dialog::Slide::none:
        return;
    case Dialog::Slide::from_above:
        letter.y = sum(letter.y, 2);
        break;
    case Dialog::Slide::from_below:
        letter.y = sum(letter.y, -2);
        break;
    case Dialog::Slide::from_left:
        letter.x = sum(letter.x, 2);
        break;
    }
    sprites_.show(letter);
}

// All letters share one sprite and load their tiles again in each step
void Texts::draw_page(Dialog& dialog) {
    constexpr std::uint32_t tile_size = 32;
    constexpr int colours = 15;
    TextPlace pen = dialog.corner;
    int line_shift = 0;
    std::uint32_t tiles = dialog.first_tiles;
    for (int i = dialog.page_start; i < dialog.next; ++i) {
        const int now = code(dialog, i);
        if (books_.is_letter(now)) {
            const Letter& letter = books_.letter(now);
            if (pen.x != dialog.corner.x) pen.x = sum(pen.x, letter.before);
            engine::Sprite& sprite = dialog.letter;
            sprite = {};
            sprite.animation = letter.animation;
            sprite.palette = colours;
            sprite.place = tiles;
            sprite.x = sum(pen.x, dialog.shift.x);
            sprite.y = sum(pen.y, line_shift + dialog.shift.y);
            animator_.step(sprite);
            sprites_.show(sprite);
            tiles += static_cast<std::uint32_t>(letter.tiles) * tile_size;
            pen.x = sum(pen.x, letter.width);
        } else if (is(now, Command::new_line)) {
            pen = {dialog.corner.x, sum(pen.y, line_height)};
        } else if (is(now, Command::space)) {
            pen.x = sum(pen.x, code(dialog, ++i));
        } else if (is(now, Command::down)) {
            line_shift = code(dialog, ++i);
        } else if (is(now, Command::delay) || is(now, Command::value)) {
            ++i;
        }
    }
}

}  // namespace game
