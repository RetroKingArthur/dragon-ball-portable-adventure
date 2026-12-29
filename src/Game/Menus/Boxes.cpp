#include "Game/Menus/Boxes.hpp"

#include "Game/Menus/MenuPicture.hpp"
#include "Game/Menus/PlayTime.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int chosen_palette = 5;
constexpr int other_palette = 7;

// Moves the answer of a box with two of them
void move_answer(const ScreenTools& tools, const Input& input, Action back, Action on, std::uint8_t& answer, int count) {
    const bool goes_back = input.repeated.has(back);
    if (!goes_back && !input.repeated.has(on)) return;
    tools.sound.start(menu_sound::move);
    answer = static_cast<std::uint8_t>(step_round(answer, goes_back ? -1 : 1, count));
}

}  // namespace

// ---- Box

bool Box::step(const Input& input) {
    if (loaded_ == 0) {
        load_sprites();
        ++loaded_;
        if (loads_at_once_) {
            load_frame();
            ++loaded_;
        }
        return true;
    }
    if (loaded_ == 1) {
        load_frame();
        ++loaded_;
    }
    draw();
    return react(input);
}

void Box::open_frame(int columns, int rows, int x, int y) {
    const FrameBox::Look look{.palette = 3, .order = 8, .columns = columns, .rows = rows};
    frame_ = tools_.stage.open(std::make_unique<FrameBox>(tools_, sprites_, look, x, y));
}

void Box::show_hand(MenuPlace at) {
    sprites_.animate_on(hand_);
    sprites_.show(hand_, at.x, at.y);
}

void Box::show_arrow(engine::Sprite& arrow, int x, int y, bool to_the_right) {
    arrow.mirrored = to_the_right;
    sprites_.show(arrow, x, y);
}

// ---- ChoiceBox

namespace {

const char* name(ChoiceBox::Kind kind) {
    switch (kind) {
    case ChoiceBox::Kind::story_character: return "story_character";
    case ChoiceBox::Kind::fight: return "fight";
    default: return "extra";
    }
}

}  // namespace

int ChoiceBox::unlocked_extras() const {
    const std::uint8_t menu = tools_.saves.now().unlocks.menu;
    return ((menu & 0x10) != 0 ? 1 : 0) + ((menu & 0x80) != 0 ? 1 : 0);
}

int ChoiceBox::shown_lines() const {
    return static_cast<int>(std::ranges::count_if(lines_, &Line::shown));
}

void ChoiceBox::load_sprites() {
    hand_ = add("hand");
    const int count = kind_ == Kind::extra ? 4 : 2;
    for (int i = 0; i < count; ++i) lines_.push_back({add(name(kind_), i)});
    if (kind_ != Kind::extra) return;
    // The last two have to be earned
    const std::uint8_t menu = tools_.saves.now().unlocks.menu;
    lines_[2].shown = (menu & 0x10) != 0;
    lines_[3].shown = (menu & 0x80) != 0;
    if (unlocked_extras() == 2) frame_ = open_menu_picture(tools_, MenuPicture::long_choice);  // too long for a frame, a picture takes its place
}

void ChoiceBox::load_frame() {
    if (!frame_) open_frame(3, 1, 60, 56);
}

void ChoiceBox::draw() {
    constexpr int waiting_palette = 8;
    constexpr std::array extras{"two_extras", "three_extras", "four_extras"};
    const std::string places = kind_ == Kind::extra ? extras[static_cast<std::size_t>(unlocked_extras())] : name(kind_);
    int number = 0;
    for (Line& line : lines_) {
        if (!line.shown) continue;
        const MenuPlace at = layout_.place(places, number);
        line.text.palette = number == answer_ ? chosen_palette : waiting_palette;
        sprites_.animate_and_show(line.text, at.x, at.y);
        ++number;
    }
    show_hand(layout_.place("hand_at_" + places, answer_));
}

bool ChoiceBox::react(const Input& input) {
    move_answer(tools_, input, Action::up, Action::down, answer_, shown_lines());
    return true;
}

// ---- SoundTest

SoundTest::SoundTest(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer) : Box(tools, place, answer) {
    for (const engine::Json& song : tools.music["sound_test_songs"].list()) lists_[0].push_back(song.whole());
    for (const engine::Json& song : tools.music["sound_test_sounds"].list()) lists_[1].push_back(song.whole());
}

void SoundTest::load_sprites() {
    hand_ = add("hand");
    texts_ = {add("sound_test"), add("sound_test", 1)};
    arrow_ = add("arrow");
    for (engine::Sprite& digit : digits_) digit = add("digit");
}

void SoundTest::load_frame() { open_frame(3, 1, 60, 61); }

void SoundTest::draw() {
    show_hand(layout_.place("hand_at_sound_test", answer_));
    for (const int y : {85, 109}) {
        show_arrow(arrow_, 126, y, false);
        show_arrow(arrow_, 166, y, true);
    }
    for (int list = 0; list < 2; ++list) {
        engine::Sprite& text = texts_[static_cast<std::size_t>(list)];
        const MenuPlace at = layout_.place("sound_test", list);
        text.palette = list == answer_ ? chosen_palette : other_palette;
        sprites_.animate_and_show(text, at.x, at.y);
    }
    for (int list = 0; list < 2; ++list) draw_number(list);
}

void SoundTest::draw_number(int list) {
    const int number = numbers_[static_cast<std::size_t>(list)];
    const std::array<int, 3> digits{number / 100, number / 10 % 10, number % 10};
    for (int i = 0; i < 3; ++i) {
        engine::Sprite& digit = digits_[static_cast<std::size_t>(list * 3 + i)];
        digit.animation.variant = static_cast<std::uint8_t>(first_digit + digits[static_cast<std::size_t>(i)]);
        digit.palette = list == answer_ ? chosen_palette : other_palette;
        sprites_.animate_and_show(digit, 138 + i * 10, list == 0 ? 85 : 109);
    }
}

bool SoundTest::react(const Input& input) {
    move_answer(tools_, input, Action::up, Action::down, answer_, 2);
    const std::vector<int>& list = lists_[answer_];
    int& number = numbers_[answer_];
    const bool left = input.repeated.has(Action::left);
    if (left || input.repeated.has(Action::right)) {
        tools_.sound.start(menu_sound::move);
        number = step_round(number, left ? -1 : 1, static_cast<int>(list.size()));
    }
    if (input.pressed.has(Action::confirm)) {
        tools_.sound.stop_all();
        tools_.sound.start(list[static_cast<std::size_t>(number)]);
    } else if (input.pressed.has(Action::back)) {
        tools_.sound.stop_all();
        tools_.sound.start(menu_sound::music);
        answer_ = box_closed;
        return false;
    }
    return true;
}

// ---- EraseBox

void EraseBox::begin() {
    slot_ = tools_.saves.now().slot;
    play_time_ = play_time_digits(tools_.saves.now().play_time);
}

void EraseBox::load_sprites() {
    hand_ = add("hand");
    texts_ = {add("erase_ask"), add("erase_ask", 1)};
    yes_ = add("yes");
    no_ = add("no");
    for (engine::Sprite& digit : digits_) digit = add("digit");
}

void EraseBox::load_frame() { open_frame(4, 2, 48, 51); }

void EraseBox::draw() {
    const bool asks = state_ == State::ask || state_ == State::ask_again;
    const char* const text = state_ == State::ask ? "erase_ask" : state_ == State::ask_again ? "erase_ask_again" : "erased";
    for (int i = 0; i < (asks ? 2 : 1); ++i) {
        engine::Sprite& line = texts_[static_cast<std::size_t>(i)];
        const MenuPlace at = layout_.place(text, i);
        line.animation = layout_.sprite(text, i).animation;
        sprites_.animate_and_show(line, at.x, at.y);
    }
    if (asks) {
        yes_.palette = answer_ == 1 ? chosen_palette : other_palette;
        sprites_.show(yes_, 158, 120);
        no_.palette = answer_ == 0 ? chosen_palette : other_palette;
        sprites_.show(no_, 92, 120);
        show_hand(layout_.place("hand_at_erase", answer_));
    }
    if (state_ == State::ask) draw_slot();
}

// The number of the slot and how long it was played
void EraseBox::draw_slot() {
    constexpr int slot_colon = 10;
    constexpr int end = 11;
    constexpr int time_colon = 12;
    const std::array<int, 8> signs{slot_ + 1, slot_colon, play_time_[0], play_time_[1], time_colon, play_time_[2], play_time_[3], end};
    for (std::size_t i = 0; i < signs.size(); ++i) {
        digits_[i].animation.variant = static_cast<std::uint8_t>(first_digit + signs[i]);
        sprites_.animate_and_show(digits_[i], i == 0 ? 119 : 123 + static_cast<int>(i) * 8, 72);
    }
}

bool EraseBox::react(const Input& input) {
    constexpr int stays = 60;
    if (state_ == State::erase) erase();
    if (state_ == State::erased) {
        if (++time_ <= stays) return true;
        answer_ = save_erased;
        return false;
    }
    move_answer(tools_, input, Action::left, Action::right, answer_, 2);
    const bool goes_on = input.pressed.has(Action::confirm) ? confirm() : true;
    if (goes_on && input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        answer_ = box_closed;
        return false;
    }
    if (!goes_on) answer_ = box_closed;
    return goes_on;
}

bool EraseBox::confirm() {
    if (answer_ != 1) {
        tools_.sound.start(menu_sound::back);
        return false;
    }
    if (state_ == State::ask) {
        tools_.sound.start(menu_sound::choose);
        answer_ = 0;
        state_ = State::ask_again;
    } else {
        tools_.sound.start(menu_sound::start);
        state_ = State::erase;
    }
    return true;
}

void EraseBox::erase() {
    SavedGames& saves = tools_.saves;
    saves.forget_everything_noted();
    saves.clear(saves.now().slot);
    saves.write();
    saves.forget_slot_settings();
    saves.now().story_state = saves.best_story_state();
    saves.now().settings &= 0xfe;
    saves.write_settings();
    state_ = State::erased;
}

// ---- CharacterBox

CharacterBox::CharacterBox(const ScreenTools& tools, std::uint32_t place, std::uint8_t& answer, Opener opener)
    : Box(tools, place, answer), opener_(opener), choices_(read_choices(tools.assets)) {}

void CharacterBox::begin() {
    if (opener_ != Opener::main_menu) return;
    open_frame(3, 2, 59, y());
    loads_at_once_ = true;
}

int CharacterBox::number_of(const ScreenTools& tools, int character) {
    const auto choices = read_choices(tools.assets);
    const auto found = std::ranges::find(choices, character, &Choice::character);
    return found == choices.end() ? 0 : static_cast<int>(found - choices.begin());
}

std::vector<CharacterBox::Choice> CharacterBox::read_choices(const engine::Assets& assets) {
    std::vector<Choice> choices;
    const engine::Json table = assets.table("characters");
    for (const engine::Json& entry : table.list()) {
        const auto number = [&](const char* name) { return entry[name].whole(); };
        const engine::Json::List& shift = entry["shift"].list();
        choices.push_back({number("character"), {static_cast<std::uint16_t>(number("animation")), static_cast<std::uint8_t>(number("variant"))},
                           {shift.at(0).whole(), shift.at(1).whole()}});
    }
    return choices;
}

void CharacterBox::load_sprites() {
    constexpr int figure_tiles = 0xa0;
    constexpr std::uint8_t from_level_choice = 1;  // of map_reason
    arrow_ = add("character_arrow");
    if (opener_ == Opener::main_menu) arrow_.palette = 10;
    if (tools_.saves.now().map_reason != from_level_choice) tools_.palettes.load_sprites(layout_.colours("figures"), 160);
    figure_ = sprites_.add({.animation = choice(0).figure, .palette = 15, .order = 0, .tiles = figure_tiles}, MenuSprites::Colours::own);
}

void CharacterBox::load_frame() {
    buttons_ = {add("character_buttons"), add("character_buttons", 1)};
    if (!frame_) open_frame(3, 2, 59, y());
}

bool CharacterBox::step(const Input& input) {
    return done_ || Box::step(input);
}

void CharacterBox::draw() {
    constexpr int x = 59;
    show_arrow(arrow_, x + 12, y() + 58, false);
    show_arrow(arrow_, x + 108, y() + 58, true);
    const Choice& now = choice(answer_);
    figure_.animation = now.figure;
    sprites_.animate_on(figure_);
    sprites_.show(figure_, x + 61 + now.shift.x, y() + 51 + now.shift.y);
    sprites_.show(buttons_[0], x + 2, y() + 104);
    sprites_.show(buttons_[1], x + 76, y() + 104);
}

bool CharacterBox::react(const Input& input) {
    const int count = static_cast<int>(choices_.size());
    const bool left = input.repeated.has(Action::left);
    if (left || input.repeated.has(Action::right)) {
        tools_.sound.start(menu_sound::move);
        const std::uint32_t found = tools_.saves.now().progress.characters;
        do answer_ = static_cast<std::uint8_t>(step_round(answer_, left ? -1 : 1, count));
        while ((found >> choice(answer_).character & 1) == 0);
    }
    if (input.pressed.has(Action::confirm)) {
        tools_.sound.start(menu_sound::start);
        tools_.stage.choose_character(choice(answer_).character);
    } else if (input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        answer_ = box_closed;
    } else {
        return true;
    }
    if (opener_ == Opener::main_menu) return false;
    answer_ = box_closed;
    done_ = true;
    return true;
}

}  // namespace game
