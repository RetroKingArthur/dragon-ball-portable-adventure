#include "Game/Menus/Main/SaveSlots.hpp"

#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Menus/PlayTime.hpp"
#include "Game/Menus/Main/Title.hpp"

#include <algorithm>
#include <vector>

namespace game {
namespace {

constexpr int middle = 120;
constexpr int difficulties = 3;

}  // namespace

SaveSlots::SaveSlots(const ScreenTools& tools, int cursor) : tools_(tools), layout_(tools.assets, "save-slots"), fade_(tools.display), sprites_(tools), cursor_(cursor) {
    const engine::Json words = tools.assets.table("words");
    const engine::Json::List& look = words["new_game"].list();
    new_game_ = {static_cast<std::uint16_t>(look.at(0).whole()), static_cast<std::uint8_t>(look.at(1).whole())};
}

void SaveSlots::begin() {
    tools_.sound.stop_all();
    tools_.display.begin_with_sprites(true);
    tools_.display.clear();
}

bool SaveSlots::step(const Input& input) {
    switch (state_) {
    case State::load:
        load();
        break;
    case State::fade_in:
        draw();
        if (fade_.step()) state_ = State::choose;
        break;
    case State::choose:
        decision_ = react(input);
        draw();
        if (decision_ != Decision::none) state_ = State::begin_fade_out;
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

void SaveSlots::load() {
    constexpr int sprite_parts = 7;
    const int part = loaded_++;
    if (part < sprite_parts) {
        add_sprites(part);
    } else if (part < sprite_parts + count) {
        read(part - sprite_parts);
    } else if (part == sprite_parts + count) {
        background_ = tools_.stage.open(Scenery::save_slots);
    } else if (part == sprite_parts + count + 1) {
        fade_.begin_in(engine::Display::Shade::black);
    } else {
        tools_.palettes.load_sprites(layout_.colours("sprites"), 0);
        colour_slots();
        tools_.sound.start(menu_sound::music);
        state_ = State::fade_in;
    }
}

void SaveSlots::add_sprites(int part) {
    struct Part {
        engine::Sprite* sprite;
        const char* name;
        int number;
    };
    std::vector<Part> all;
    std::map<std::string, int> used;
    const auto add = [&](engine::Sprite& sprite, const char* name) { all.push_back({&sprite, name, used[name]++}); };
    for (engine::Sprite& half : title_) add(half, "title");
    add(left_, "arrows");
    add(right_, "arrows");
    add(hand_, "hand");
    for (Slot& slot : slots_) add(slot.frame, "frames");
    for (Slot& slot : slots_) add(slot.name, "names");
    add(confirm_, "confirm");
    for (Slot& slot : slots_) add(slot.difficulty_text, "difficulties");
    for (Slot& slot : slots_)
        for (engine::Sprite& mark : slot.marks) add(mark, "marks");
    for (Slot& slot : slots_)
        for (engine::Sprite& digit : slot.time) add(digit, "play_time");
    for (engine::Sprite& button : buttons_) add(button, "buttons");

    constexpr std::array<std::size_t, 8> starts{0, 5, 10, 15, 20, 25, 31, 38};
    const auto index = static_cast<std::size_t>(part);
    for (std::size_t i = starts[index]; i < starts[index + 1]; ++i) {
        const Part& now = all[i];
        *now.sprite = sprites_.add(layout_.sprite(now.name, now.number), now.sprite == &hand_ ? MenuSprites::Colours::own : MenuSprites::Colours::from_menu);
    }
}

void SaveSlots::read(int number) {
    Slot& slot = slots_[static_cast<std::size_t>(number)];
    Save& save = tools_.saves.now();
    save.slot = static_cast<std::uint8_t>(number);
    if (!tools_.saves.read()) tools_.saves.new_game(number);
    if (save.progress.levels != 0) {
        slot.use = Slot::Use::used;
    } else {
        slot.use = Slot::Use::empty;
        save.difficulty = 1;
    }
    // The first level is not finished yet: for the original nobody has played here
    if (const StoryPlace* const place = tools_.saves.place(); place != nullptr) {
        slot.use = Slot::Use::used;
        save.difficulty = place->chosen_difficulty;
        save.play_time = std::max(save.play_time, place->play_time);
    } else if (const auto difficulty = tools_.saves.chosen_difficulty()) {
        slot.use = Slot::Use::used;
        save.difficulty = *difficulty;
    }
    slot.difficulty = save.difficulty;
    slot.play_time = play_time_digits(save.play_time);
    tools_.saves.note_story_state();
    if (save.settings == 0) tools_.saves.add_slot_settings();
    slot.finished = save.progress.levels > Save::last_of_first_story;
    slot.complete = Unlocks::has(save.unlocks.stored, Unlocks::complete);
}

SaveSlots::Decision SaveSlots::react(const Input& input) {
    Slot& slot = slots_[static_cast<std::size_t>(cursor_)];
    if (input.pressed.has(Action::confirm)) {
        if (start_slot()) return Decision::slot;
    } else if (input.pressed.has(Action::back)) {
        tools_.sound.start(menu_sound::back);
        if (slot.use != Slot::Use::choosing) return Decision::back;
        slot.use = Slot::Use::empty;
    }
    if (slot.use == Slot::Use::choosing)
        choose_difficulty(input);
    else
        move_cursor(input);
    return Decision::none;
}

// A new game needs a difficulty first
bool SaveSlots::start_slot() {
    Slot& slot = slots_[static_cast<std::size_t>(cursor_)];
    if (slot.use == Slot::Use::empty) {
        slot.use = Slot::Use::choosing;
        tools_.sound.start(menu_sound::choose);
        return false;
    }
    Save& save = tools_.saves.now();
    save.slot = static_cast<std::uint8_t>(cursor_);
    if (!tools_.saves.read()) tools_.saves.new_game(cursor_);
    save.difficulty = static_cast<std::uint8_t>(slot.difficulty);
    if ((save.settings & 1) == 0) tools_.saves.add_slot_settings();
    tools_.sound.start(menu_sound::start);
    slot.use = Slot::Use::used;
    return true;
}

void SaveSlots::choose_difficulty(const Input& input) {
    constexpr int arrow_palette = 2;
    int& difficulty = slots_[static_cast<std::size_t>(cursor_)].difficulty;
    const bool left = input.repeated.has(Action::left);
    const bool right = input.repeated.has(Action::right);
    if (left || right) {
        tools_.sound.start(menu_sound::move);
        difficulty = step_round(difficulty, left ? -1 : 1, difficulties);
    }
    if (left || !right) left_.palette = arrow_palette;
    if (!left) right_.palette = arrow_palette;
    sprites_.animate(left_);
    sprites_.animate(right_);
}

void SaveSlots::move_cursor(const Input& input) {
    const bool up = input.repeated.has(Action::up);
    if (!up && !input.repeated.has(Action::down)) return;
    tools_.sound.start(menu_sound::move);
    cursor_ = step_round(cursor_, up ? -1 : 1, count);
    colour_slots();
}

void SaveSlots::colour_slots() {
    struct Look {
        int marks, name, frame, time, difficulty;
    };
    constexpr Look chosen{8, 1, 5, 1, 3};
    constexpr Look other{8, 9, 7, 9, 6};
    for (int number = 0; number < count; ++number) {
        Slot& slot = slots_[static_cast<std::size_t>(number)];
        const Look& look = number == cursor_ ? chosen : other;
        const auto colour = [&](engine::Sprite& sprite, int palette) {
            sprite.palette = palette;
            sprites_.animate(sprite);
        };
        for (engine::Sprite& mark : slot.marks) colour(mark, look.marks);
        colour(slot.name, look.name);
        colour(slot.frame, look.frame);
        for (engine::Sprite& digit : slot.time) colour(digit, look.time);
        colour(slot.difficulty_text, look.difficulty);
    }
}

void SaveSlots::leave() {
    tools_.display.begin_with_sprites(true);
    tools_.display.clear();
    if (decision_ == Decision::slot) {
        tools_.saves.write();
        tools_.saves.note_chosen();
        tools_.stage.start(std::make_unique<MainMenu>(tools_, 0));
    } else {
        tools_.saves.read_settings();
        tools_.stage.start(std::make_unique<Title>(tools_, engine::Display::Shade::black));
    }
    tools_.saves.add_slot_settings();
    tools_.saves.now().language = 2;
}

void SaveSlots::draw() {
    sprites_.animate_and_show(hand_, middle - 85, y_of(cursor_));
    for (engine::Sprite& part : title_) sprites_.show(part, middle, 27);
    sprites_.show_buttons(buttons_);
    for (int number = 0; number < count; ++number) draw_slot(number);
    draw_difficulties();
}

void SaveSlots::draw_slot(int number) {
    Slot& slot = slots_[static_cast<std::size_t>(number)];
    const int y = y_of(number);
    sprites_.show(slot.frame, middle, y);
    sprites_.show(slot.name, middle - 49, y - 7);
    if (slot.finished) sprites_.show(slot.marks[0], middle + 75, y);
    if (slot.complete) sprites_.show(slot.marks[1], middle + 87, y);
    if (number == cursor_ && slot.use == Slot::Use::choosing) {
        sprites_.show(left_, middle - 14, y + 4);
        right_.mirrored = true;
        sprites_.show(right_, middle + 65, y + 4);
    }
    if (slot.use == Slot::Use::used) draw_play_time(number);
}

void SaveSlots::draw_play_time(int number) {
    Slot& slot = slots_[static_cast<std::size_t>(number)];
    const engine::AnimationName zero = layout_.sprite("play_time").animation;
    constexpr int colon = 10;
    const std::array<int, 5> signs{slot.play_time[0], slot.play_time[1], colon, slot.play_time[2], slot.play_time[3]};
    for (std::size_t i = 0; i < signs.size(); ++i) {
        engine::Sprite& sprite = slot.time[i];
        sprite.animation = {zero.number, static_cast<std::uint8_t>(zero.variant + signs[i])};
        sprites_.animate_and_show(sprite, middle - 65 + static_cast<int>(i) * 8, y_of(number) + 6);
    }
}

void SaveSlots::draw_difficulties() {
    for (int number = 0; number < count; ++number) {
        Slot& slot = slots_[static_cast<std::size_t>(number)];
        const bool empty = slot.use == Slot::Use::empty;
        slot.difficulty_text.animation = empty ? new_game_ : layout_.sprite("difficulties", slot.difficulty).animation;
        sprites_.animate_and_show(slot.difficulty_text, middle + (empty ? 23 : 26), y_of(number) + 3);
    }
    if (slots_[static_cast<std::size_t>(cursor_)].use == Slot::Use::choosing) sprites_.show(confirm_, middle - 64, y_of(cursor_) + 6);
}

}  // namespace game
