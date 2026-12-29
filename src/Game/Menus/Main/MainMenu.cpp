#include "Game/Menus/Main/MainMenu.hpp"

#include "Game/Levels/Level.hpp"
#include "Game/Menus/Boxes.hpp"
#include "Game/Menus/Main/SaveSlots.hpp"
#include "Game/Menus/Main/SettingsMenu.hpp"

namespace game {
namespace {

// Bits of Unlocks::menu
constexpr std::uint8_t story_finished = 0x1;
constexpr std::uint8_t two_more_items = 0x2;
constexpr std::uint8_t everything_found = 0x10;

constexpr int survival_unlock = 53;
constexpr std::int16_t no_story_fight = -1;

// Extras, in the order of their box
constexpr int second_small_game = 0;
constexpr int first_small_game = 1;
constexpr int boss_parade = 2;

}  // namespace

void MainMenu::begin() {
    tools_.display.begin_with_sprites(true);
    extended_ = (tools_.saves.now().unlocks.menu & two_more_items) != 0;
    tools_.display.clear();
    tools_.palettes.load_background(layout_.colours("background"), 0);
    tools_.stage.choose_character(0);
}

bool MainMenu::step(const Input& input) {
    switch (state_) {
    case State::load:
        load();
        break;
    case State::fade_in:
        show_corners();
        draw();
        if (fade_.step()) state_ = State::choose;
        break;
    case State::choose:
        show_corners();
        draw();
        if (react(input)) state_ = State::chosen;
        break;
    case State::chosen:
        draw();
        if (corners_.is_chosen() && cursor_ != no_item) {
            corners_.ask();
            state_ = State::ask_to_quit;
            break;
        }
        open_box();
        state_ = box_ ? State::box : State::begin_fade_out;
        break;
    case State::box:
        draw();
        box(input);
        break;
    case State::character_box:
        character_box();
        break;
    case State::ask_to_quit:
        draw();
        ask_to_quit(input);
        break;
    case State::begin_fade_out: {
        const bool into_white = cursor_ == static_cast<int>(Item::story) && (tools_.saves.now().unlocks.menu & story_finished) == 0;
        fade_.begin_out(into_white ? engine::Display::Shade::white : engine::Display::Shade::black);
        draw();
        tools_.saves.now().fight.story_fight = no_story_fight;
        state_ = State::fade_out;
        break;
    }
    case State::fade_out:
        draw();
        if (!fade_.step()) break;
        background_.reset();
        state_ = quits_ ? State::quit : State::leave;
        break;
    case State::leave:
        leave();
        return false;
    case State::quit:  // the screen stays black until the program ends
        corners_.quit();
        break;
    }
    return true;
}

// One part in each step
void MainMenu::load() {
    const auto add = [&](const char* name, int number = 0) {
        return sprites_.add(layout_.sprite(name, number), MenuSprites::Colours::from_menu, 1);
    };
    Unlocks& unlocks = tools_.saves.now().unlocks;
    switch (loaded_++) {
    case 0:
        title_ = {add("title"), add("title", 1)};
        add("unused");
        for (int i = 0; i < 3; ++i) texts_[static_cast<std::size_t>(i)] = add("items", i);
        if (Unlocks::has(unlocks.stored, Unlocks::complete)) unlocks.menu |= everything_found;
        break;
    case 1:
        for (int i = 3; i < most_items; ++i) texts_[static_cast<std::size_t>(i)] = add("items", i);
        for (int i = 0; i < 3; ++i) frames_[static_cast<std::size_t>(i)] = add("frames", i);
        background_ = tools_.stage.open(Scenery::menu);
        fade_.begin_in(engine::Display::Shade::black);
        break;
    default: {
        for (int i = 3; i < most_items; ++i) frames_[static_cast<std::size_t>(i)] = add("frames", i);
        buttons_ = {add("buttons"), add("buttons", 1)};
        tools_.palettes.load_sprites(layout_.colours("sprites"), 0);
        tools_.sound.start(menu_sound::music);
        state_ = State::fade_in;
        break;
    }
    }
}

// The background comes in parts, and sets up all layers before it
void MainMenu::show_corners() {
    constexpr int until_it_is_there = Level::parts + 4;
    if (++background_steps_ >= until_it_is_there) corners_.show();
}

void MainMenu::ask_to_quit(const Input& input) {
    const LowerCorners::Answer answer = corners_.react(input);
    if (answer == LowerCorners::Answer::none) return;
    quits_ = answer == LowerCorners::Answer::quit;
    if (!quits_) MenuPanel::hide(tools_.display);
    state_ = quits_ ? State::begin_fade_out : State::choose;
}

// The items stand in two columns. QUIT is below the right one, where there is one
void MainMenu::move_cursor(const Input& input) {
    const int count = items();
    if (corners_.is_chosen()) {
        const bool up = input.repeated.has(Action::up), down = input.repeated.has(Action::down), left = input.repeated.has(Action::left);
        if (!up && !down && !left) return;
        tools_.sound.start(menu_sound::move);
        corners_.choose(false);
        cursor_ = up ? count - 1 : down ? 1 : count - 2;
        return;
    }
    const bool goes_to_quit = (input.repeated.has(Action::down) && cursor_ >= count - 2) || (input.repeated.has(Action::up) && cursor_ < 2);
    if (corners_.has_quit() && goes_to_quit) {
        tools_.sound.start(menu_sound::move);
        corners_.choose(true);
        cursor_ = count - 1;
        return;
    }
    if (input.repeated.has(Action::up) || input.repeated.has(Action::down)) {
        tools_.sound.start(menu_sound::move);
        cursor_ = step_round(cursor_, input.repeated.has(Action::up) ? -2 : 2, count);
    }
    if (input.repeated.has(Action::left) || input.repeated.has(Action::right)) {
        tools_.sound.start(menu_sound::move);
        if (input.repeated.has(Action::left)) cursor_ ^= 1;
        if (input.repeated.has(Action::right)) cursor_ ^= 1;
    }
}

bool MainMenu::react(const Input& input) {
    move_cursor(input);
    if (input.pressed.has(Action::confirm)) {
        tools_.sound.start(cursor_ == static_cast<int>(Item::level_choice) && !corners_.is_chosen() ? menu_sound::start : menu_sound::choose);
        return true;
    }
    if (input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        cursor_ = no_item;
        return true;
    }
    return false;
}

void MainMenu::open_box() {
    const auto open = [&](ChoiceBox::Kind kind, std::uint8_t& answer) {
        corners_.hide();
        box_ = tools_.stage.open(std::make_unique<ChoiceBox>(tools_, sprites_.place(), answer, kind));
    };
    const Unlocks& unlocks = tools_.saves.now().unlocks;
    switch (static_cast<Item>(cursor_)) {
    case Item::story:
        if ((unlocks.menu & story_finished) != 0) open(ChoiceBox::Kind::story_character, story_character_);
        break;
    case Item::fight:
        if (Unlocks::has(unlocks.stored, survival_unlock)) open(ChoiceBox::Kind::fight, fight_kind_);
        break;
    case Item::extras:
        open(ChoiceBox::Kind::extra, extra_);
        break;
    default:
        break;
    }
}

void MainMenu::close_box() {
    tools_.display.show_background(1, false);
    box_.reset();
}

void MainMenu::box(const Input& input) {
    if (input.pressed.has(Action::confirm)) {
        tools_.sound.start(menu_sound::start);
        close_box();
        if (cursor_ == static_cast<int>(Item::extras) && extra_ >= boss_parade) {
            extra_character_ = 0;
            box_ = tools_.stage.open(
                std::make_unique<CharacterBox>(tools_, sprites_.place(), extra_character_, CharacterBox::Opener::main_menu));
            state_ = State::character_box;
        } else {
            state_ = State::begin_fade_out;
        }
    } else if (input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        close_box();
        state_ = State::choose;
    }
}

void MainMenu::character_box() {
    if (box_->running()) return;
    if (extra_character_ == box_closed) {
        box_ = tools_.stage.open(std::make_unique<ChoiceBox>(tools_, sprites_.place(), extra_, ChoiceBox::Kind::extra));
        state_ = State::box;
    } else {
        state_ = State::begin_fade_out;
    }
}

Destination MainMenu::destination() const {
    switch (static_cast<Item>(cursor_)) {
    case Item::fight:
        return fight_kind_ == 0 ? Destination::versus : Destination::survival;
    case Item::link:
        return Destination::link_versus;
    case Item::level_choice:
        return Destination::level_choice;
    case Item::extras:
        if (extra_ == second_small_game) return Destination::second_small_game;
        if (extra_ == first_small_game) return Destination::first_small_game;
        return extra_ == boss_parade && (tools_.saves.now().unlocks.menu & everything_found) != 0 ? Destination::boss_parade : Destination::small_fry;
    default:
        return Destination::story_map;
    }
}

void MainMenu::leave() {
    Save& save = tools_.saves.now();
    constexpr std::uint8_t for_story = 0;
    constexpr std::uint8_t for_level_choice = 1;
    constexpr std::uint8_t from_menu = 2;
    if (cursor_ == no_item) {
        tools_.stage.start(std::make_unique<SaveSlots>(tools_, save.slot));
    } else if (cursor_ == static_cast<int>(Item::options)) {
        tools_.stage.start(make_options(tools_));
    } else if (cursor_ == static_cast<int>(Item::story)) {
        save.map_reason = for_story;
        const StoryPlace* const place = tools_.saves.place();
        if (place != nullptr && place->character == (story_character_ == 0 ? 0 : 1)) {
            tools_.stage.go_to(Destination::story_place);
        } else if (save.progress.levels != 0) {
            save.map_start = from_menu;
            tools_.stage.go_to(Destination::story_map, story_character_ == 0 ? 0 : 1);
        } else {
            save.unlocks.new_level = 1;
            tools_.stage.go_to(Destination::story_beginning);
        }
    } else {
        if (cursor_ == static_cast<int>(Item::level_choice)) {
            save.map_reason = for_level_choice;
            save.map_start = from_menu;
        }
        tools_.stage.go_to(destination());
    }
}

void MainMenu::draw() {
    for (engine::Sprite& part : title_) sprites_.show(part, 120, 27);
    sprites_.show_buttons(buttons_);
    for (int i = 0; i < items(); ++i) {
        const MenuPlace at = layout_.place(extended_ ? "six_items" : "four_items", i);
        const bool chosen = i == cursor_ && !corners_.is_chosen();
        engine::Sprite& text = texts_[static_cast<std::size_t>(i)];
        engine::Sprite& frame = frames_[static_cast<std::size_t>(i)];
        text.palette = chosen ? 2 : 7;
        frame.palette = chosen ? 6 : 9;
        sprites_.animate_and_show(text, at.x, at.y);
        sprites_.animate_and_show(frame, at.x, at.y);
    }
}

}  // namespace game
