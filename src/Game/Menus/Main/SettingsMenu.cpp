#include "Game/Menus/Main/SettingsMenu.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Menus/Boxes.hpp"
#include "Game/Menus/Collection/Collection.hpp"
#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Menus/Main/Title.hpp"
#include "Game/Texts/OwnWords.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

constexpr std::uint8_t sound_test_unlock = 0x20;  // of Unlocks::menu

constexpr MenuPanel::Box panel{20, 48, 200, 104};
constexpr int hand_x = 40;
struct ActionLine {
    Action action;
    const char* name;
};
constexpr std::array<ActionLine, 6> actions{{
    {Action::jump, "JUMP"},
    {Action::attack, "ATTACK"},
    {Action::guard, "GUARD"},
    {Action::charge, "CHARGE"},
    {Action::menu, "STATUS"},
    {Action::pause, "PAUSE"},
}};
constexpr std::size_t usual_buttons = actions.size();  // the line behind them

constexpr LineList::Form few{.first_y = 61, .distance = 18, .seen = 5, .value_x = 132, .value_end = 209};
constexpr LineList::Form six{.first_y = 58, .distance = 15, .seen = 6, .value_x = 132, .value_end = 209};
constexpr LineList::Form seven{.first_y = 57, .distance = 13, .seen = 7, .value_x = 132, .value_end = 209};
constexpr LineList::Form more{.first_y = 63, .distance = 13, .seen = 6, .value_x = 132, .value_end = 209};  // with room for the arrows
constexpr LineList::Form of_buttons{.first_y = 57, .distance = 13, .seen = 7, .value_x = 116, .value_end = 240};
const LineList::Form& form_for(std::size_t count) { return count > seven.seen ? more : count == seven.seen ? seven : count == six.seen ? six : few; }

std::string choice(std::string_view value) { return "< " + std::string(value) + " >"; }

}  // namespace

std::unique_ptr<Screen> make_options(const ScreenTools& tools) {
    return std::make_unique<SettingsMenu>(tools);
}

SettingsMenu::SettingsMenu(const ScreenTools& tools)
    : tools_(tools), choices_(*tools.choices), layout_(tools.assets, "options"), fade_(tools.display), sprites_(tools), panel_(tools, panel) {}

void SettingsMenu::begin() {
    tools_.display.begin_with_sprites(true);
    devices_ = choices_.devices();
    language_ = choices_.language();
    list_entries();
}

void SettingsMenu::list_entries() {
    entries_ = {Entry::collection};
    if ((tools_.saves.now().unlocks.menu & sound_test_unlock) != 0) entries_.push_back(Entry::sound_test);
    if (choices_.has_languages()) entries_.push_back(Entry::language);
    if (choices_.has_voices()) entries_.push_back(Entry::voices);
    if (choices_.has_music()) entries_.push_back(Entry::music);
    const std::optional<bool> is_full = choices_.full_screen();
    if (is_full) entries_.push_back(Entry::full_screen);
    if (is_full.value_or(true)) entries_.push_back(Entry::picture_size);
    if (!choices_.borders().empty()) entries_.push_back(Entry::borders);
    if (!choices_.picture_filter().empty()) entries_.push_back(Entry::picture_filter);
    if (devices_.can_be_chosen) entries_.push_back(Entry::device);
    if (choices_.has_buttons_to_choose()) entries_.push_back(Entry::buttons);
    entries_.push_back(Entry::erase);
}

// The hand stays at its line. When that is gone, the next one has its place
void SettingsMenu::list_again() {
    const Entry chosen = entries_[options_.chosen()];
    list_entries();
    write_options();
    if (const auto found = std::ranges::find(entries_, chosen); found != entries_.end()) options_.choose(static_cast<std::size_t>(found - entries_.begin()));
    write_options();
}

bool SettingsMenu::step(const Input& input) {
    switch (state_) {
    case State::load:
        load();
        state_ = State::wait_for_background;
        break;
    case State::wait_for_background: {
        // It comes in parts, and sets up all layers before it. Until then the screen is black
        constexpr int until_it_is_there = Level::parts + 4;
        if (++waited_ < until_it_is_there) break;
        tools_.palettes.load_sprites(layout_.colours("sprites"), 0);
        write_options();
        tools_.sound.start(menu_sound::music);
        state_ = State::fade_in;
        break;
    }
    case State::fade_in:
        follow_devices();
        draw();
        if (fade_.step()) state_ = State::options;
        break;
    case State::options:
        follow_devices();
        follow_language();
        if (choices_.full_screen() != is_full_) list_again();  // also with a key, or by the system
        react_to_options(input);
        draw();
        break;
    case State::box:
        box();
        break;
    case State::buttons:
        follow_devices();
        react_to_buttons(input);
        draw();
        break;
    case State::wait_for_button:
        follow_devices();
        if (state_ == State::wait_for_button) wait_for_button();
        draw();
        break;
    case State::wait_for_release:
        follow_devices();
        // Otherwise the button that was chosen would already do what it does from now on
        if (input.held.bits() == 0) state_ = State::buttons;
        draw();
        break;
    case State::begin_fade_out:
        fade_.begin_out(engine::Display::Shade::black);
        draw();
        state_ = State::fade_out;
        break;
    case State::fade_out:
        draw();
        if (!fade_.step()) break;
        background_.reset();
        state_ = State::leave;
        break;
    case State::leave:
        leave();
        return false;
    }
    return true;
}

void SettingsMenu::load() {
    MenuPanel::hide(tools_.display);
    load_sprites();
    background_ = tools_.stage.open(Scenery::menu);
    fade_.begin_in(engine::Display::Shade::black);
}

void SettingsMenu::load_sprites() {
    sprites_.begin_again();
    sprites_.add_all(title_, layout_, "title");
    hand_ = sprites_.add(layout_.sprite("hand"));
    sprites_.add_all(signs_, layout_, "buttons");
}

// ---- The options

bool SettingsMenu::move(const Input& input, LineList& list) {
    if (!list.move(input)) return false;
    tools_.sound.start(menu_sound::move);
    return true;
}

void SettingsMenu::react_to_options(const Input& input) {
    if (move(input, options_)) write_options();
    const Entry entry = entries_[options_.chosen()];
    if (entry != Entry::music) end_example();
    if (input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        leave_for(Next::main_menu);
    } else if (entry == Entry::language || entry == Entry::voices || entry == Entry::music) {
        if (input.repeated.has(Action::left))
            change_speech(entry, -1);
        else if (input.repeated.has(Action::right) || input.pressed.has(Action::confirm))
            change_speech(entry, 1);
    } else if (entry == Entry::picture_size) {
        if (input.repeated.has(Action::left))
            change_size(-1);
        else if (input.repeated.has(Action::right) || input.pressed.has(Action::confirm))
            change_size(1);
    } else if (entry == Entry::borders) {
        if (input.pressed.has(Action::left) || input.pressed.has(Action::right) || input.pressed.has(Action::confirm)) {
            tools_.sound.start(menu_sound::move);
            choices_.change_borders();
            write_options();
        }
    } else if (entry == Entry::picture_filter) {
        if (input.repeated.has(Action::left))
            change_filter(-1);
        else if (input.repeated.has(Action::right) || input.pressed.has(Action::confirm))
            change_filter(1);
    } else if (entry == Entry::full_screen) {
        if (input.pressed.has(Action::left) || input.pressed.has(Action::right) || input.pressed.has(Action::confirm)) {
            tools_.sound.start(menu_sound::move);
            choices_.change_full_screen();
        }
    } else if (entry == Entry::device) {
        if (input.repeated.has(Action::left))
            change_device(-1);
        else if (input.repeated.has(Action::right) || input.pressed.has(Action::confirm))
            change_device(1);
    } else if (input.pressed.has(Action::confirm)) {
        tools_.sound.start(entry == Entry::collection ? menu_sound::start : menu_sound::choose);
        if (entry == Entry::collection) {
            leave_for(Next::collection);
        } else if (entry == Entry::buttons) {
            state_ = State::buttons;
            buttons_.choose(0);
            write_buttons();
        } else {
            open_box();
        }
    }
}

void SettingsMenu::change_size(int by) {
    tools_.sound.start(menu_sound::move);
    choices_.change_picture_size(by);
    list_again();  // the line for the borders comes and goes
}

void SettingsMenu::change_speech(Entry entry, int by) {
    tools_.sound.start(menu_sound::move);
    if (entry == Entry::language) return choices_.change_language(by);  // comes before the next step
    if (entry == Entry::music) {
        choices_.change_music(by);
        write_options();
        constexpr int title_music = 1;  // the menu's own is the same in all of them
        tools_.sound.start(title_music);
        plays_example_ = true;
        return;
    }
    choices_.change_voices(by);
    write_options();
    constexpr int somebody_speaks = 900;
    tools_.sound.start(somebody_speaks);
}

void SettingsMenu::end_example() {
    if (std::exchange(plays_example_, false)) tools_.sound.start(menu_sound::music);
}

// Everything that is seen here comes anew
void SettingsMenu::follow_language() {
    if (choices_.language() == language_) return;
    language_ = choices_.language();
    layout_ = MenuLayout(tools_.assets, "options");
    tools_.palettes.load_sprites(layout_.colours("sprites"), 0);
    load_sprites();
    write_options();
}

void SettingsMenu::change_filter(int by) {
    tools_.sound.start(menu_sound::move);
    choices_.change_picture_filter(by);
    write_options();
}

void SettingsMenu::change_device(int by) {
    tools_.sound.start(menu_sound::move);
    choices_.change_device(by);
    follow_devices();
}

// The player may take the other one, or a controller may come or go, whatever is open here
void SettingsMenu::follow_devices() {
    PlayerChoices::Devices now = choices_.devices();
    if (now == devices_) return;
    const bool is_other_one = now.uses_controller != devices_.uses_controller;
    devices_ = std::move(now);
    list_again();
    if (!is_on_buttons()) return;
    // The button was asked of the other one
    if (is_other_one && state_ == State::wait_for_button) state_ = State::wait_for_release;
    write_buttons();
}

void SettingsMenu::open_box() {
    MenuPanel::hide(tools_.display);
    answer_ = 0;
    if (entries_[options_.chosen()] == Entry::sound_test) {
        tools_.sound.stop_all();
        box_ = tools_.stage.open(std::make_unique<SoundTest>(tools_, sprites_.place(), answer_));
    } else {
        box_ = tools_.stage.open(std::make_unique<EraseBox>(tools_, sprites_.place(), answer_));
    }
    state_ = State::box;
}

void SettingsMenu::box() {
    draw();
    if (answer_ == save_erased) {
        leave_for(Next::title);
    } else if (answer_ == box_closed) {
        box_.reset();
        state_ = State::options;
        write_options();
    }
}

// ---- The buttons

void SettingsMenu::react_to_buttons(const Input& input) {
    if (move(input, buttons_)) write_buttons();
    if (input.pressed.has(Action::confirm)) {
        tools_.sound.start(menu_sound::choose);
        if (buttons_.chosen() == usual_buttons) {
            choices_.take_usual_buttons();
            show_new_buttons();
        } else {
            choices_.begin_to_wait();
            state_ = State::wait_for_button;
            write_buttons();
        }
    } else if (input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        choices_.keep_buttons();
        state_ = State::options;
        write_options();
    }
}

void SettingsMenu::wait_for_button() {
    if (!choices_.take_button_for(actions[buttons_.chosen()].action)) return;
    tools_.sound.start(menu_sound::start);
    show_new_buttons();
}

void SettingsMenu::show_new_buttons() {
    state_ = State::wait_for_release;
    write_buttons();
}

// ---- The end

void SettingsMenu::leave_for(Next next) {
    end_example();
    choices_.keep_device();
    choices_.keep_language();
    next_ = next;
    state_ = State::begin_fade_out;
}

void SettingsMenu::leave() {
    switch (next_) {
    case Next::main_menu:
        tools_.stage.start(std::make_unique<MainMenu>(tools_, static_cast<int>(MainMenu::Item::options)));
        break;
    case Next::collection:
        tools_.stage.start(std::make_unique<Collection>(tools_));
        break;
    case Next::title:
        tools_.saves.read_settings();
        tools_.stage.start(std::make_unique<Title>(tools_, engine::Display::Shade::black));
        break;
    }
}

// ---- What is seen

void SettingsMenu::write_options() {
    is_full_ = choices_.full_screen();
    std::vector<LineList::Line> lines;
    const auto line = [&](std::string_view text) { lines.push_back({std::string(tools_.words(text)), {}}); };
    const auto line_with = [&](std::string_view text, std::string_view value) { lines.push_back({std::string(tools_.words(text)), choice(tools_.words(value))}); };
    for (const Entry entry : entries_) {
        switch (entry) {
        case Entry::collection: line("COLLECTION"); break;
        case Entry::sound_test: line("SOUND TEST"); break;
        case Entry::language: line_with("LANGUAGE", OwnWords::name_of_language(choices_.language())); break;
        case Entry::voices: line_with("VOICES", choices_.voices()); break;
        case Entry::music: line_with("MUSIC", choices_.music()); break;
        case Entry::full_screen: line_with("FULL SCREEN", is_full_.value_or(false) ? "ON" : "OFF"); break;
        case Entry::picture_size: line_with("ASPECT RATIO", choices_.picture_size()); break;
        case Entry::borders: line_with("BORDERS", choices_.borders()); break;
        case Entry::picture_filter: line_with("FILTER", choices_.picture_filter()); break;
        case Entry::device: line_with("CONTROLS", devices_.chosen); break;
        case Entry::buttons: line("BUTTONS"); break;
        case Entry::erase: line("ERASE SAVE DATA"); break;
        }
    }
    options_.take(std::move(lines), form_for(entries_.size()));
    if (is_on_buttons()) return;
    show(options_);
}

void SettingsMenu::write_buttons() {
    std::vector<LineList::Line> lines;
    for (const auto& [action, name] : actions) {
        const bool waits = lines.size() == buttons_.chosen() && state_ == State::wait_for_button;
        lines.push_back({std::string(tools_.words(name)), waits ? std::string(tools_.words("PRESS A BUTTON")) : choices_.buttons_of(action)});
    }
    lines.push_back({std::string(tools_.words("DEFAULTS")), {}});
    buttons_.take(std::move(lines), of_buttons);
    show(buttons_);
}

void SettingsMenu::show(const LineList& list) {
    panel_.clear();
    list.write(panel_);
    panel_.show(tools_.display);
}

void SettingsMenu::draw() {
    for (engine::Sprite& part : title_) sprites_.show(part, 120, 27);
    sprites_.show_buttons(signs_);
    if (box_ != nullptr) return;  // it has its own hand
    sprites_.animate_on(hand_);
    sprites_.show(hand_, hand_x, (is_on_buttons() ? buttons_ : options_).middle_of_chosen());
}

}  // namespace game
