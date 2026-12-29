#include "Game/Outcome/ResultScreen.hpp"

#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Outcome/PointsPanel.hpp"

#include <array>

namespace game {
namespace {

constexpr int text = 0;  // the backgrounds
constexpr int near = 1;
constexpr int far = 2;
constexpr int music = 25;

// Bits of the main menu
constexpr std::uint8_t stages_are_there = 0x08;
constexpr std::uint8_t sound_test_is_there = 0x20;

}  // namespace

ResultScreen::ResultScreen(const ScreenTools& tools, After what) : tools_(tools), what_(what) {}

bool ResultScreen::step(const Input& input) {
    constexpr int fade_in = 30;
    constexpr int fade_out = 60;
    constexpr int stays = 180;
    switch (state_) {
    case State::open:
        open();
        state_ = State::load;
        break;
    case State::load:
        load();
        state_ = State::begin_fade_in;
        break;
    case State::begin_fade_in:
        state_ = State::fade_in;
        break;
    case State::fade_in:
        if (fade(fade_in, false)) state_ = State::wait;
        break;
    case State::wait:
        if (time_ < stays)
            ++time_;
        else if (input.pressed.has(Action::confirm) || input.pressed.has(Action::back) || input.pressed.has(Action::pause))
            state_ = State::begin_fade_out;
        break;
    case State::begin_fade_out:
        tools_.display.shade_layers(engine::Display::Shade::black, engine::Display::everything, 0);
        time_ = 0;
        for (int player = 0; player < 4; ++player) tools_.sound.player(player).fade_out(4);
        state_ = State::fade_out;
        break;
    case State::fade_out:
        if (fade(fade_out, true)) state_ = State::faded_out;
        break;
    case State::faded_out:
        state_ = State::unlock;
        break;
    case State::unlock:
        unlock();
        state_ = notes_.empty() ? State::end : State::show_note;
        break;
    case State::show_note:
        waiting_ = std::make_shared<WaitingForNote>();
        tools_.stage.show_note(notes_.front(), waiting_);
        notes_.erase(notes_.begin());
        state_ = State::wait_for_note;
        break;
    case State::wait_for_note:
        if (waiting_->busy()) break;
        if (notes_.empty()) tools_.display.hide_all();
        state_ = notes_.empty() ? State::end : State::show_note;
        break;
    case State::end:
        state_ = State::leave;
        break;
    case State::leave:
        leave();
        return false;
    }
    return true;
}

void ResultScreen::open() {
    constexpr std::array<engine::Colour, 256> black{};
    engine::Display& display = tools_.display;
    display.begin_with_sprites(false);
    display.hide_all();
    display.place(text, {.tiles = 3, .map = 15, .priority = 0});
    display.place(near, {.tiles = 0, .map = 28, .priority = 1, .wide = true, .high = true});
    display.place(far, {.tiles = 2, .map = 20, .priority = 2, .wide = true, .high = true});
    for (int background = 0; background < 4; ++background) display.scroll(background, 0, 0);
    display.shade_layers(engine::Display::Shade::white, engine::Display::everything, engine::Display::full);
    display.clear_backgrounds();
    tools_.palettes.load_background(black, 0);
    tools_.sound.start(music);
}

void ResultScreen::load() {
    engine::Display& display = tools_.display;
    show("116", text, 15, 1);
    if (what_ == After::survival) {
        constexpr int x = 269;
        constexpr int y = 296;
        show("results/near", near, 2, 9);
        show("results/far", far, 11, 2);
        display.scroll(near, x, y);
        display.scroll(far, x, y);
        display.show_background(far, true);
    } else {
        const bool all_bosses = what_ == After::boss_parade;
        show(all_bosses ? "027" : "025", near, 0, all_bosses ? 10 : 8);
        display.show_sprites();
        points_ = tools_.stage.open(std::make_unique<PointsPanel>(tools_, all_bosses ? PointsPanel::Counts::points : PointsPanel::Counts::enemies));
    }
    display.show_background(text, true);
    display.show_background(near, true);
}

void ResultScreen::show(const std::string& name, int background, int palette, int palettes) {
    engine::Picture picture = tools_.assets.picture(name);
    picture.keep_colours(0, palettes);
    if (palettes == 1) picture.set_palette(palette);
    tools_.display.show(picture, background, palette);
    tools_.display.set_backdrop_black();
}

bool ResultScreen::fade(int steps, bool to_black) {
    ++time_;
    const int done = time_ * engine::Display::full / steps;
    tools_.display.set_fade(to_black ? done : engine::Display::full - done);
    if (time_ < steps) return false;
    time_ = 0;
    return true;
}

void ResultScreen::unlock() {
    constexpr int king_piccolo = 6;
    constexpr int goggles = 41;
    constexpr std::uint32_t last_ball = 0x40000000;
    Save& save = tools_.saves.now();
    tools_.display.clear_pictures();
    if (what_ == After::survival) {
        if ((save.unlocks.menu & stages_are_there) == 0) notes_.push_back(Note::stages);
        save.unlocks.menu |= stages_are_there;
        if (save.fight.fighters[0] == king_piccolo && !Unlocks::has(save.unlocks.found, goggles)) {
            save.store(goggles);
            notes_.push_back(Note::mechagoggles);
        }
    } else if (what_ == After::boss_parade) {
        if ((save.unlocks.menu & sound_test_is_there) == 0) notes_.push_back(Note::sound_test);
        save.unlocks.menu |= sound_test_is_there;
    } else {
        save.progress.items_stored |= last_ball;
        save.progress.items |= last_ball;
        notes_.push_back(Note::saving);
    }
}

void ResultScreen::leave() {
    constexpr std::uint8_t no_reason = 255;
    constexpr int one_on_one = 1;
    constexpr int extras = 5;
    Save& save = tools_.saves.now();
    tools_.display.clear_colours();
    tools_.display.end_effect();
    save.map_reason = no_reason;
    save.unknown_1e = -1;
    tools_.stage.end_mode();
    tools_.stage.end_all();
    tools_.stage.start(std::make_unique<MainMenu>(tools_, what_ == After::survival ? one_on_one : extras));
}

}  // namespace game
