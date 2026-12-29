#include "Game/Menus/Collection/Collection.hpp"

#include "Game/Menus/Boxes.hpp"
#include "Game/Menus/Main/SettingsMenu.hpp"

namespace game {
namespace {

constexpr int music = 6;
constexpr engine::Fade::Way quick{.speed = 4 * engine::Fade::usual_speed};

}  // namespace

Collection::Collection(const ScreenTools& tools, std::function<void()> back_to_level)
    : tools_(tools), back_to_level_(std::move(back_to_level)), layout_(tools.assets, "collection"), fade_(tools.display), sprites_(tools), pages_(tools, sprites_), in_status_(back_to_level_ != nullptr) {
    if (in_status_) status_.emplace(tools, sprites_);
}

void Collection::begin() {
    tools_.display.begin_with_sprites(true);
    tools_.display.clear();
}

bool Collection::step(const Input& input) {
    switch (state_) {
    case State::load:
        if (load()) state_ = State::fade_in;
        break;
    case State::fade_in:
        draw();
        if (fade_.step()) state_ = status_ ? State::status : State::pages;
        break;
    case State::status:
        draw();
        choose_in_status(input);
        break;
    case State::pages:
        draw();
        choose_in_pages(input);
        break;
    case State::character_box:
        character_box();
        break;
    case State::begin_fade_out:
        begin_fade_out();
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

bool Collection::load() {
    switch (loaded_++) {
    case 0:
        if (!status_) background_ = tools_.stage.open(Scenery::menu);
        break;
    case 1:
        if (status_)
            status_->load_sprites();
        else
            sprites_.add_all(title_, layout_, "title");
        break;
    case 2:
        pages_.load_sprites();
        break;
    case 3:
        if (status_)
            fade_.begin_in(engine::Display::Shade::white, quick);
        else
            fade_.begin_in(engine::Display::Shade::black);
        break;
    case 4:
        pages_.read_found();
        break;
    case 5:
        if (status_) status_->read_numbers();
        break;
    case 6:
        load_pictures();
        load_colours();
        break;
    default:
        tools_.display.show_background(1, true);  // the moving background has turned it off
        tools_.sound.stop_player(0);
        tools_.sound.start_or_change(music);
        return true;
    }
    return false;
}

void Collection::load_pictures() {
    constexpr std::ptrdiff_t palette_size = 16;
    auto frame = tools_.assets.picture("menus/collection");
    frame.colours.erase(frame.colours.begin(), frame.colours.begin() + palette_size);  // the first one is black
    frame.colours.resize(palette_size);
    tools_.display.place(1, {.tiles = 3, .map = 20, .priority = 0});
    tools_.display.show(frame, 1, 14);
    tools_.display.show_background(1, true);
    if (!status_) return;
    auto status = tools_.assets.picture("menus/level-status");
    status.colours.resize(palette_size);
    tools_.display.place(2, {.tiles = 2, .map = 22, .priority = 1});
    tools_.display.show(status, 2, 13);
    tools_.display.show_background(2, true);
}

void Collection::load_colours() { tools_.palettes.load_sprites(layout_.colours("sprites"), 0); }

void Collection::choose_in_status(const Input& input) {
    using Entry = LevelStatusPanel::Entry;
    if (input.repeated.has(Action::up) || input.repeated.has(Action::down)) {
        tools_.sound.start(menu_sound::move);
        in_status_ = false;
        state_ = State::pages;
    } else if (status_->can_change_entry() && (input.repeated.has(Action::left) || input.repeated.has(Action::right))) {
        tools_.sound.start(menu_sound::move);
        status_->change_entry();
    }

    if (input.pressed.has(Action::confirm)) {
        const bool character = status_->entry() == Entry::character;
        tools_.sound.start(character ? menu_sound::choose : menu_sound::start);
        if (!in_status_) return;
        if (character)
            open_character_box();
        else
            state_ = State::begin_fade_out;
    } else if (input.pressed.has(Action::back) || input.pressed.has(Action::menu)) {
        tools_.sound.start(menu_sound::back);
        if (in_status_) state_ = State::begin_fade_out;
    }
}

void Collection::choose_in_pages(const Input& input) {
    pages_.turn(input);
    if (pages_.move(input, status_.has_value()) != CollectionPages::Move::none) {
        in_status_ = true;
        state_ = State::status;
    }
    if (input.pressed.has(Action::back) || (status_ && input.pressed.has(Action::menu))) {
        tools_.sound.start(menu_sound::back);
        if (!in_status_) state_ = State::begin_fade_out;
    }
}

void Collection::open_character_box() {
    in_status_ = false;
    answer_ = static_cast<std::uint8_t>(CharacterBox::number_of(tools_, tools_.stage.level_status().character));
    box_ = tools_.stage.open(std::make_unique<CharacterBox>(tools_, sprites_.place(), answer_, CharacterBox::Opener::collection));
    tools_.display.show_background(1, false);
    state_ = State::character_box;
}

void Collection::character_box() {
    if (answer_ == box_closed) {
        tools_.display.show_background(1, true);
        in_status_ = true;
        box_.reset();
        answer_ = 0;
        load_colours();
        status_->load_face();
        state_ = State::status;
    }
    status_->draw(in_status_);
}

void Collection::begin_fade_out() {
    if (status_)
        fade_.begin_out(engine::Display::Shade::white, quick);
    else
        fade_.begin_out(engine::Display::Shade::black);
}

void Collection::leave() {
    tools_.sound.stop(music);
    if (status_)
        back_to_level_();
    else
        tools_.stage.start(make_options(tools_));
}

void Collection::draw() {
    if (status_) {
        status_->draw(in_status_);
    } else {
        // The third part of the title is loaded but never shown
        sprites_.show(title_[0], 119, 26);
        sprites_.show(title_[1], 119, 26);
        sprites_.show(title_[3], 176, 27);
    }
    pages_.draw(!in_status_);
}

}  // namespace game
