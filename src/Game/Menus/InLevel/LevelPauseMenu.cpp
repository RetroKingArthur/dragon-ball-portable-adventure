#include "Game/Menus/InLevel/LevelPauseMenu.hpp"

#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Menus/QuitLine.hpp"
#include "Game/Texts/OwnWords.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int background = 0;
constexpr int columns = 32;
constexpr int left = 9;  // the place of both boxes
constexpr int top = 6;
constexpr int first_tile = 0x273;
constexpr int first_colour = 13 * engine::Picture::row_of_colours;
constexpr std::size_t first_line_colour = 8;  // two lines: in each box the first one is bright

constexpr int pause_sound = 112;
constexpr int cursor_sound = 100;
constexpr int confirm_sound = 101;
constexpr int back_sound = 102;

// One more line above the lower edge
void add_quit_line(engine::Picture& box, const quit_line::Tiles& words) {
    constexpr int tile_size = 32;
    constexpr int before_line = 2;  // tiles of the frame
    constexpr int tiles = quit_line::width / 8;
    const auto width = static_cast<std::size_t>(box.width);
    const std::size_t last = box.map.size() - width;
    const std::vector<std::uint16_t> line(box.map.begin() + static_cast<std::ptrdiff_t>(last - width), box.map.begin() + static_cast<std::ptrdiff_t>(last));
    box.map.insert(box.map.begin() + static_cast<std::ptrdiff_t>(last), line.begin(), line.end());
    constexpr int tile_bits = 0x3ff;
    const int first = static_cast<int>(box.tiles.size()) / tile_size;
    for (int i = 0; i < tiles; ++i) {
        std::uint16_t& cell = box.map[last + static_cast<std::size_t>(before_line + i)];
        cell = static_cast<std::uint16_t>((cell & ~tile_bits & 0xf000) | (first + i));
    }
    box.tiles.insert(box.tiles.end(), words.begin(), words.end());
    ++box.height;
}

engine::Picture box(const ScreenTools& tools, const std::string& name, bool has_quit_line = false) {
    engine::Picture result = tools.assets.picture("pause/" + name);
    if (has_quit_line) add_quit_line(result, quit_line::tiles(tools.words.language()));
    result.move_tiles(first_tile);
    return result;
}

void draw(engine::Display& display, const engine::Picture& box) {
    constexpr int tile_size = 32;
    display.load_tiles(background, box.tiles, first_tile * tile_size);
    display.show_rows(box, background, 0, box.height, left, top);
}

}  // namespace

LevelPauseMenu::LevelPauseMenu(const ScreenTools& tools, LevelPause& level, WayOut way_out)
    : tools_(tools), level_(level), way_out_(way_out), has_quit_line_(way_out == WayOut::map),
      choice_(box(tools, way_out == WayOut::map ? "back-to-map" : "quit-game", has_quit_line_)), question_(box(tools, "question")) {}

void LevelPauseMenu::play(int sound) {
    if (level_.has_effects()) tools_.sound.start_effect(sound);
}

LevelPauseMenu::~LevelPauseMenu() {
    level_.end();
    if (state_ != State::fades_out) level_.show_status_again();
}

void LevelPauseMenu::begin() {
    level_.begin();
    // The signs go, but the number of hits stays beside the box
    constexpr int beside_hits = 21;
    tools_.display.wipe_rows(background, 4, 7, level_.shows_hits() ? beside_hits : columns);
    tools_.display.forget_new_calls();
    show_choice();
    play(pause_sound);
}

bool LevelPauseMenu::step(const Input& input) {
    if (state_ == State::leaves) return false;
    if (state_ == State::fades_out) {
        if (!fade_->done()) return true;
        level_.close_level();
        fade_->show(tools_.display);
        tools_.stage.end_all();
        if (quits_)
            tools_.stage.quit_to_main_menu();
        else
            tools_.stage.start(std::make_unique<MainMenu>(tools_, 0));
        return false;
    }

    tools_.display.forget_new_calls();
    if (state_ == State::question)
        answer(input);
    else if (!choose(input))
        return false;
    if (state_ == State::fades_out || !input.pressed.has(Action::pause)) return true;
    play(pause_sound);
    return false;
}

bool LevelPauseMenu::choose(const Input& input) {
    if (move_cursor(input)) load_colours(choice_, cursor_);
    if (!input.pressed.has(Action::confirm)) return true;
    play(confirm_sound);
    if (cursor_ == 0) return false;
    quits_ = cursor_ == 2;
    show_question();
    return true;
}

void LevelPauseMenu::answer(const Input& input) {
    if (move_cursor(input)) load_colours(question_, cursor_);
    const bool back = input.pressed.has(Action::back);
    if (!back && !input.pressed.has(Action::confirm)) return;
    if (back || cursor_ == 0) {
        play(back_sound);
        show_choice();
    } else {
        play(confirm_sound);
        leave();
    }
}

bool LevelPauseMenu::move_cursor(const Input& input) {
    const bool up = input.repeated.has(Action::up);
    const bool down = input.repeated.has(Action::down);
    if (!up && !down) return false;
    cursor_ = std::clamp(cursor_ + (down ? 1 : 0) - (up ? 1 : 0), 0, lines() - 1);
    play(cursor_sound);
    return true;
}

void LevelPauseMenu::leave() {
    constexpr int first_row = 5;
    constexpr int rows = 9;
    if (way_out_ == WayOut::main_menu || quits_) {
        fade_ = &tools_.fades.start(engine::ScreenFade::Way::to_black);
        tools_.display.wipe_rows(background, first_row, rows);
        state_ = State::fades_out;
        return;
    }
    level_.leave_to_map();
    tools_.display.wipe_rows(background, first_row, rows, left + question_.width);
    state_ = State::leaves;
}

void LevelPauseMenu::show_choice() {
    state_ = State::choice;
    cursor_ = 0;
    load_colours(choice_, cursor_);
    // The menu can have ended when this happens
    tools_.display.call_in_blank([&display = tools_.display, box = choice_, width = question_.width, height = question_.height] {
        display.fill_map(background, left, top, width, height, 0);
        draw(display, box);
    });
}

void LevelPauseMenu::show_question() {
    state_ = State::question;
    cursor_ = 0;
    load_colours(question_, cursor_);
    tools_.display.call_in_blank([&display = tools_.display, box = question_] { draw(display, box); });
}

void LevelPauseMenu::load_colours(const engine::Picture& box, int bright_line) {
    auto colours = box.colours;
    const engine::Colour bright = colours[first_line_colour];
    const engine::Colour dark = colours[first_line_colour + 1];
    if (bright_line != 0) std::swap(colours[first_line_colour], colours[first_line_colour + 1]);
    if (state_ == State::choice && has_quit_line_) {
        if (bright_line == 2) colours[first_line_colour + 1] = dark;
        colours[quit_line::ink] = bright_line == 2 ? bright : dark;
    }
    tools_.palettes.load_background(colours, first_colour);
}

}  // namespace game
