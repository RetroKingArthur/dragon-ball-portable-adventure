#include "Game/Menus/Main/Title.hpp"

#include "Game/Menus/MenuPicture.hpp"
#include "Game/Menus/Main/SaveSlots.hpp"

namespace game {
namespace {

constexpr int title_music = 1;
constexpr int intro_after = 0x1531;  // steps

}  // namespace

void Title::begin() {
    tools_.display.begin_with_sprites(false);
    tools_.display.clear_pictures();
    ++tools_.saves.now().title_time;
    tools_.sound.start_or_continue(title_music);
}

bool Title::step(const Input& input) {
    auto& time = tools_.saves.now().title_time;
    switch (state_) {
    case State::first:
        ++time;
        set_up();
        state_ = State::fade_in;
        break;
    case State::fade_in:
        ++time;
        if (!fade_.step()) break;
        show_picture();
        state_ = State::wait;
        break;
    case State::wait:
        ++time;
        wait(input);
        break;
    case State::pressed:
        blink_fast();
        break;
    case State::fade_out:
        if (!fade_.step()) break;
        tools_.palettes.load_background(std::array<engine::Colour, 1>{}, 0);
        state_ = State::leave;
        break;
    case State::leave:
        leave();
        return false;
    }
    return true;
}

void Title::set_up() {
    background_ = tools_.stage.open(Scenery::title);
    fade_.begin_in(from_);
    sign_ = sprites_.add(layout_.sprite("sign"), MenuSprites::Colours::own);
    sprites_.add(layout_.sprite("colours_only"), MenuSprites::Colours::own);  // never shown, but its colours are used
}

void Title::show_picture() {
    picture_ = open_menu_picture(tools_, MenuPicture::title);
    constexpr int first = 0xd0;
    tools_.palettes.load_background(layout_.colours("picture"), first);
}

void Title::wait(const Input& input) {
    constexpr int shown = 60;
    constexpr int length = 90;
    if (blink_ <= shown) sprites_.show(sign_, 120, 120);
    if (input.pressed.has(Action::pause) || input.pressed.has(Action::confirm)) {
        tools_.sound.start(menu_sound::start);
        state_ = State::pressed;
        return;
    }
    if (++blink_ > length) blink_ = 0;
    if (tools_.saves.now().title_time > intro_after) {
        tools_.saves.now().title_time = 0;
        fade_out(true);
    }
}

void Title::blink_fast() {
    constexpr int shown = 5;
    constexpr int length = 10;
    constexpr int steps = 29;
    if (blink_ <= shown) sprites_.show(sign_, 120, 120);
    if (++blink_ > length) blink_ = 0;
    if (++pressed_ == steps + 1) fade_out(false);
}

void Title::fade_out(bool to_intro) {
    to_intro_ = to_intro;
    fade_.begin_out(Shade::black);
    state_ = State::fade_out;
}

void Title::leave() {
    tools_.display.begin_with_sprites(false);
    background_.reset();
    picture_.reset();
    if (to_intro_) {
        tools_.saves.now().title_time = 0;
        tools_.stage.go_to(Destination::intro);
    } else {
        tools_.stage.start(std::make_unique<SaveSlots>(tools_, tools_.saves.now().settings >> 4 & 3));
    }
}

}  // namespace game
