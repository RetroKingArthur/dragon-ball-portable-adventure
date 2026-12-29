#include "Game/Ending/Ending.hpp"

#include "Game/Ending/Flyers.hpp"
#include "Game/Ending/EndingNames.hpp"
#include "Game/Ending/EndingPictures.hpp"
#include "Game/Screens/TimedFade.hpp"
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Menus/Main/Title.hpp"

#include <algorithm>
#include <string>

namespace game {
namespace {

constexpr int names_background = 0;
constexpr int pictures_background = 1;
constexpr int sky_background = 3;
constexpr int song = 2;
constexpr int first_picture_comes = 180;

EndingFlyer::Pauses read_pauses(const engine::Json& list) {
    EndingFlyer::Pauses pauses{};
    std::ranges::transform(list.list(), pauses.begin(), [](const engine::Json& steps) { return steps.whole(); });
    return pauses;
}

engine::AnimationName read_animation(const engine::Json& pair) {
    return {static_cast<std::uint16_t>(pair.list().at(0).whole()), static_cast<std::uint8_t>(pair.list().at(1).whole())};
}

const char* name_of(Ending::Hero hero) { return hero == Ending::Hero::goku ? "goku" : "krillin"; }

}  // namespace

Ending::Ending(const ScreenTools& tools, Hero hero) : tools_(tools), hero_(hero), data_(tools.assets.table("ending")) {}

void Ending::fade(bool in, int steps) {
    fade_ = tools_.stage.open(std::make_unique<TimedFade>(tools_.display, in ? TimedFade::Way::in : TimedFade::Way::out, steps));
}

void Ending::prepare_flight() {
    static constexpr const char* names[figures]{"rider", "cloud", "trail", "unused", "far", "far_trail"};
    constexpr int off_the_screen = -64;
    engine::Display& display = tools_.display;
    display.begin_with_sprites(true);
    for (const int background : {pictures_background, sky_background}) display.show_background(background, true);
    display.place(names_background, {.tiles = 1, .map = 30, .priority = 3});
    display.place(pictures_background, {.tiles = 3, .map = 28, .priority = 0, .wide = true});
    for (const int background : {0, 1, 2}) display.scroll(background, 0, 0);
    display.darken(engine::Display::black);
    display.clear_pictures();
    sky_ = tools_.stage.open_sky();
    display.clear_colours();
    tools_.sound.start(song);

    const engine::Json& looks = data_["sprites"][name_of(hero_)];
    for (std::size_t i = 0; i < figures; ++i) {
        const SpriteLook look = read_sprite_look(looks[names[i]]);
        engine::Sprite& sprite = sprites_[i];
        sprite.animation = look.animation;
        sprite.palette = look.palette;
        sprite.order = look.order % engine::SpriteList::orders;
        sprite.place = tools_.sprite_room.take(look.tiles);
        sprite.x = sprite.y = off_the_screen;
        sprite.keeps_colours = hero_ == Hero::krillin && (i == cloud || i == trail);
        tools_.animator.step(sprite);
    }
    sky_->begin();
}

void Ending::take_off() {
    constexpr int trail_of_plane = -30;
    constexpr int trail_of_goku = -16;
    // The lower part of the screen belongs to the names
    tools_.display.open_window({.left = 0, .top = 96, .right = 255, .bottom = 160, .inside = {.layers = 1 << names_background}, .outside = {}});
    const auto& looks = data_["rider"][name_of(hero_)].list();
    const NimbusRider::Surprise surprise{read_animation(looks.at(1)), read_animation(looks.at(2))};
    rider_ = tools_.stage.open(std::make_unique<NimbusRider>(tools_, NimbusRider::Sprites{sprites_[rider], sprites_[cloud], sprites_[trail]}, surprise,
                                                             read_pauses(data_["pauses"]["rider"]), flyers_leave_));
    far_flyer_ = tools_.stage.open(std::make_unique<FarFlyer>(tools_, sprites_[far], sprites_[far_trail],
                                                       hero_ == Hero::goku ? trail_of_plane : trail_of_goku, read_pauses(data_["pauses"]["far"]),
                                                       flyers_leave_));
}

void Ending::land() {
    tools_.display.close_window();
    for (const engine::Sprite& sprite : sprites_) tools_.sprite_room.give_back(sprite.place);
    for (auto* companion : {&pictures_, &names_, &fade_, &rider_, &far_flyer_}) companion->reset();
    sky_->end();
}

// It has no colours of its own: those of the names are still there
void Ending::show_page() {
    tools_.display.hide_all();
    tools_.display.show_background(names_background, true);
    tools_.display.show(tools_.assets.picture("ending/rights"), names_background, 0);
}

void Ending::store() {
    tools_.display.clear_pictures();
    Save& save = tools_.saves.now();
    Note note = Note::saving;
    if (hero_ == Hero::krillin) {
        if (save.finish_second_story()) note = Note::hot_pot;
    } else if (save.finish_story()) {
        note = static_cast<Note>(data_["note"].whole());
    }
    first_note_ = note;
}

void Ending::finish() {
    tools_.display.close_window();
    tools_.display.clear_colours();
    tools_.display.end_effect();
    tools_.stage.end_all();
    tools_.display.clear_pictures();
    tools_.stage.start(std::make_unique<Title>(tools_, engine::Display::Shade::black));
}

void Ending::fly() {
    switch (state_) {
    case State::start:
        prepare_flight();
        time_ = 0;
        state_ = State::take_off;
        break;
    case State::take_off:
        take_off();
        state_ = State::brighten;
        break;
    case State::brighten:
        fade(true, 20);
        names_ = tools_.stage.open(std::make_unique<EndingNames>(tools_, data_["names"]));
        state_ = State::wait_for_light;
        break;
    case State::wait_for_light:
        if (!fade_->running()) state_ = State::show_pictures;
        break;
    case State::show_pictures:
        if (time_ < first_picture_comes) break;
        pictures_ = tools_.stage.open(std::make_unique<EndingPictures>(tools_, data_["pictures"], pictures_over_));
        state_ = State::wait_for_pictures;
        break;
    case State::wait_for_pictures:
        if (!*pictures_over_) break;
        *flyers_leave_ = true;
        state_ = State::darken;
        pause_ = 141;
        break;
    case State::darken:
        fade(false, 150);
        state_ = State::wait_for_dark;
        break;
    case State::wait_for_dark:
        if (fade_->running()) break;
        state_ = State::land;
        pause_ = 1;
        break;
    case State::land:
        land();
        state_ = State::show_page;
        pause_ = 1;
        break;
    default: break;
    }
}

// The last page, and what is new from now on
void Ending::end_story(const Input& input) {
    switch (state_) {
    case State::show_page:
        show_page();
        state_ = State::brighten_page;
        pause_ = 50;
        break;
    case State::brighten_page:
        fade(true, 40);
        state_ = State::wait_for_page;
        break;
    case State::wait_for_page:
        if (!fade_->running()) state_ = State::read_page;
        break;
    case State::read_page:
        if (input.pressed.has(Action::confirm) || input.pressed.has(Action::pause)) state_ = State::darken_page;
        break;
    case State::darken_page:
        fade(false, 90);
        tools_.sound.fade_out(5);
        state_ = State::wait_for_end;
        break;
    case State::wait_for_end:
        if (fade_->running()) break;
        state_ = State::store;
        pause_ = 46;
        break;
    case State::store:
        store();
        state_ = State::tell;
        break;
    case State::tell:
        note_ = std::make_shared<WaitingForNote>();
        tools_.stage.show_note(first_note_, note_);
        state_ = State::wait_for_note;
        break;
    case State::wait_for_note:
        if (note_->busy()) break;
        tools_.display.hide_all();
        state_ = State::end;
        pause_ = 1;
        break;
    default: break;
    }
}

bool Ending::step(const Input& input) {
    ++time_;
    if (state_ != State::start && flying()) sky_->move();
    if (pause_ > 0) {
        --pause_;
        return true;
    }
    if (state_ == State::end) {
        finish();
        return false;
    }
    if (state_ <= State::land)
        fly();
    else
        end_story(input);
    return true;
}

}  // namespace game
