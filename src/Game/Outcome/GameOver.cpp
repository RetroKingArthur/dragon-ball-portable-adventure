#include "Game/Outcome/GameOver.hpp"

#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Menus/MenuSprites.hpp"

#include <algorithm>

namespace game {
namespace {

using engine::Display;

// The sprites, in the order in which they are loaded and shown
enum Part : std::size_t { cursor, face, lives_sign, tens, ones, question, yes, no, game_over };

struct Entry {
    const char* name;
    int number;
};
constexpr std::array<Entry, 9> parts{{{"cursor", 0}, {"face", 0}, {"lives_sign", 0}, {"lives", 0}, {"lives", 1}, {"continue", 0}, {"yes", 0}, {"no", 0}, {"game_over", 0}}};

constexpr std::uint8_t for_story = 0;  // of Save::map_reason
constexpr std::uint8_t from_level_choice = 1;
constexpr int lost_music = 36;
constexpr int end_music = 34;
constexpr int accepted = 105;  // a sound
constexpr int yes_palette = 5;
constexpr int no_palette = 6;

}  // namespace

void FallingText::fall() {
    constexpr int weight = 24;
    speed_ += weight;
    y_ += speed_;
}

bool FallingText::step(const Input&) {
    constexpr int floor = 0x900;
    constexpr int out_of_picture = 0x2fff;
    constexpr int most_bounces = 2;
    if (state_ == State::stands) return true;
    fall();
    if (state_ == State::falls_in && y_ >= floor) {
        y_ = floor;
        speed_ = -speed_ >> 1;
        if (bounces_++ == most_bounces) state_ = State::stands;
    }
    text_.y = static_cast<std::int16_t>(y_ >> 6);
    return y_ <= out_of_picture;
}

void FallingText::fall_out() {
    speed_ = 0;
    state_ = State::falls_out;
}

GoOnFade::GoOnFade(const ScreenTools& tools) : tools_(tools), shade_(tools.display.fade() << 8), speed_(-shade_ / steps) {}

void GoOnFade::begin() {
    using engine::ColourFade;
    ColourFade& fade = tools_.fades.start(0, engine::ColourFades::Way::from_white);
    fade.speed = ColourFade::full * 256 / (steps - 1);
    fade.position = 0;
    fade.level = 0;
    fade.target = ColourFade::full;
}

bool GoOnFade::step(const Input&) {
    shade_ += speed_;
    ++time_;
    tools_.display.set_fade(time_ < steps ? shade_ >> 8 : 0);
    return time_ < steps;
}

GameOver::GameOver(const ScreenTools& tools, Lost what)
    : tools_(tools), lost_(what), was_chosen_(tools.saves.now().map_reason == from_level_choice), layout_(tools.assets, "game-over"), setting_before_(tools.display.setting()) {
    if (what != Lost::boss_parade && what != Lost::small_fry) lives_ = static_cast<std::int8_t>(tools.saves.now().lives);
}

void GameOver::begin() {
    using engine::ColourFade;
    tools_.display.begin_with_sprites(false);
    tools_.display.hide_all();
    auto text = std::make_unique<FallingText>(sprites_[question]);
    text_ = text.get();
    text_runs_ = tools_.stage.open(std::move(text));
    if (lives_ <= 0 || !has_lives()) {
        is_over_ = true;
        state_ = State::load_end;
        return;
    }
    ColourFade& fade = tools_.fades.start(0, engine::ColourFades::Way::from_white);
    fade.kind = ColourFade::Kind::darker;
    fade.speed = -409;
    fade.position = 0x2000;
    fade.level = ColourFade::full;
    fade.target = 0;
    tools_.sound.start(lost_music);
}

bool GameOver::step(const Input& input) {
    constexpr int until_end = 30;
    bool goes_on = true;
    switch (state_) {
    case State::start:
        state_ = State::load;
        break;
    case State::load:
        load();
        break;
    case State::choose:
        choose(input);
        draw();
        break;
    case State::take_life:
        take_life();
        draw();
        break;
    case State::face_blinks:
        blink(input);
        draw();
        break;
    case State::begin_fade:
        begin_fade();
        state_ = State::wait_for_fade;
        draw();
        break;
    case State::wait_for_fade:
        draw();
        break;
    case State::give_up:
        give_up();
        draw();
        break;
    case State::text_falls_out:
        if (++time_ == until_end) state_ = State::show_end;
        draw();
        break;
    case State::load_end:
        load_sprites();
        state_ = State::show_end;
        break;
    case State::show_end:
        show_end();
        break;
    case State::end_stays:
    case State::end_fades:
        goes_on = end_stays(input);
        if (goes_on) tools_.sprites.show(sprites_[game_over]);
        break;
    }
    if (goes_on && !(fade_ && !fade_->running())) return true;
    leave();
    return false;
}

void GameOver::load_sprites() {
    constexpr int krillin = 1;
    for (std::size_t i = 0; i < sprites_.size(); ++i) {
        const SpriteLook& look = layout_.sprite(parts[i].name, parts[i].number);
        const MenuPlace place = layout_.place(parts[i].name, parts[i].number);
        engine::Sprite& sprite = sprites_[i];
        sprite = {.animation = look.animation, .x = static_cast<std::int16_t>(place.x), .y = static_cast<std::int16_t>(place.y), .order = i == question ? 15 : 16,
                  .place = tools_.sprite_room.take(look.tiles), .palette = look.palette};
        if (i == face && tools_.stage.level_status().character == krillin) {
            sprite.animation.variant = 1;
            --sprite.y;
        }
        tools_.animator.step(sprite);
    }
}

void GameOver::show_lives() {
    const int digits[]{lives_ / 10, lives_ % 10};
    for (const std::size_t i : {tens, ones}) {
        sprites_[i].animation.variant = static_cast<std::uint8_t>(digits[i - tens]);
        tools_.animator.step(sprites_[i]);
    }
}

void GameOver::load() {
    constexpr int level_picture = 0b1100;  // backgrounds
    constexpr int fight_picture = 0b0011;
    load_sprites();
    show_lives();
    tools_.display.shade_layers(Display::Shade::black, is_fight() ? fight_picture : level_picture, is_fight() ? 5 : 6);
    tools_.display.begin_with_sprites(true);
    if (is_fight()) tools_.display.show_background(1, true);
    tools_.display.show_background(2, true);
    if (!is_fight()) tools_.display.show_background(3, true);
    tools_.display.scroll(is_fight() ? 2 : 0, 0, 0);
    show_picture();
    swap_answer_colours(no_palette);
    state_ = State::choose;
}

// In front of what was seen before; there the picture gets the tiles that are left
void GameOver::show_picture() {
    engine::Picture picture = tools_.assets.picture("game-over");
    if (is_fight()) {
        constexpr int background = 2;
        tools_.display.place(background, {.tiles = 0, .map = 3, .priority = 0});
        tools_.display.show(picture, background, 0);
        return;
    }
    constexpr int background = 0;
    constexpr int palette = 15;
    constexpr int tiles_before = 0x200;
    constexpr int tile_size = 32;
    picture.move_tiles(tiles_before);
    picture.set_palette(palette);
    tools_.display.load_tiles(background, picture.tiles, tiles_before * tile_size);
    tools_.display.show_rows(picture, background, 0, picture.height, 0, 0);
    tools_.palettes.load_background(picture.colours, palette * engine::Picture::row_of_colours);
}

void GameOver::choose(const Input& input) {
    constexpr int answers = 2;
    constexpr int first_line = 94;
    constexpr int line = 16;
    const auto pressed = [&](Action action) { return input.pressed.has(action); };
    if (pressed(Action::jump) || pressed(Action::pause)) {
        state_ = answer_ == 0 ? State::take_life : State::give_up;
        tools_.sound.start(answer_ == 0 ? accepted : menu_sound::back);
        return;
    }
    const int by = input.repeated.has(Action::up) ? -1 : input.repeated.has(Action::down) ? 1 : 0;
    if (by == 0) return;
    answer_ = step_round(answer_, by, answers);
    sprites_[cursor].y = static_cast<std::int16_t>(first_line + answer_ * line);
    swap_answer_colours(yes_palette);
    swap_answer_colours(no_palette);
    tools_.sound.start(menu_sound::move);
}

void GameOver::take_life() {
    --lives_;
    show_lives();
    --tools_.saves.now().lives;
    time_ = 0;
    state_ = State::face_blinks;
}

// The answer blinks for a while, unless a button is pressed
void GameOver::blink(const Input& input) {
    constexpr int steps = 6;
    constexpr int enough = 4;
    if (++time_ == steps) {
        time_ = 0;
        yes_is_seen_ = !yes_is_seen_;
        if (yes_is_seen_ && ++blinks_ == enough) begin_fade();
        if (yes_is_seen_ && blinks_ > enough) state_ = State::begin_fade;
    }
    if (input.pressed.has(Action::confirm) || input.pressed.has(Action::back) || input.pressed.has(Action::pause)) begin_fade();
}

void GameOver::begin_fade() {
    if (!fade_) fade_ = tools_.stage.open(std::make_unique<GoOnFade>(tools_));
}

void GameOver::give_up() {
    constexpr std::uint16_t all_but_the_last_words = 0xff7f;
    using engine::ColourFade;
    is_over_ = true;
    ColourFade& fade = tools_.fades.start(0, engine::ColourFades::Way::from_white);
    fade.sprite_palettes = all_but_the_last_words;
    fade.kind = ColourFade::Kind::darker;
    fade.speed = 0x111;
    fade.position = 0;
    fade.level = 0;
    fade.target = ColourFade::full;
    time_ = 0;
    state_ = State::text_falls_out;
    text_->fall_out();
}

void GameOver::show_end() {
    is_over_ = true;
    tools_.saves.now().forget_found();
    tools_.display.begin_with_sprites(false);
    engine::ScreenFade& fade = tools_.fades.start(engine::ScreenFade::Way::from_black);
    fade.speed = -204;
    fade.level = engine::ScreenFade::full;
    fade.target = 0;
    tools_.sound.start_or_change(end_music);
    time_ = 0;
    state_ = State::end_stays;
}

// False when it is time to leave
bool GameOver::end_stays(const Input& input) {
    constexpr int long_enough = 380;
    constexpr int fade_steps = 20;
    ++time_;
    if (state_ == State::end_fades) return time_ < fade_steps;
    if (time_ < long_enough && !input.pressed.has(Action::confirm) && !input.pressed.has(Action::back)) return true;
    engine::ScreenFade& fade = tools_.fades.start(engine::ScreenFade::Way::from_black);
    fade.speed = 204;
    fade.level = 0;
    fade.target = engine::ScreenFade::full;
    for (int player = 0; player < 4; ++player) tools_.sound.player(player).fade_out(2);
    time_ = 0;
    state_ = State::end_fades;
    return true;
}

void GameOver::draw() {
    constexpr int two_digits = 10;
    engine::Sprite& hand = sprites_[cursor];
    if (!tools_.animator.step(hand)) hand.running = engine::Sprite{}.running;
    for (std::size_t i = 0; i < game_over; ++i) {
        if ((i == tens && lives_ < two_digits) || (i == yes && !yes_is_seen_)) continue;
        tools_.sprites.show(sprites_[i]);
    }
}

// Each of the two has the colours of the chosen line and those of the other one in its palette
void GameOver::swap_answer_colours(int palette) {
    constexpr int count = 7;
    const int first = palette * engine::Picture::row_of_colours + 1;
    tools_.palettes.swap_sprite_colours(first, first + count, count);
}

void GameOver::leave() {
    enum Item { story, one_on_one, chosen_level = 4, extras };
    if (is_over_) end_story();
    for (const engine::Sprite& sprite : sprites_) tools_.sprite_room.give_back(sprite.place);
    tools_.display.end_effect();
    tools_.display.restore(setting_before_);
    if (is_over_) {
        tools_.stage.end_caller_and_all();
        tools_.display.forget_calls_in_blank();
        const Item item = lost_ == Lost::survival ? one_on_one : !has_lives() ? extras : was_chosen_ ? chosen_level : story;
        tools_.stage.start(std::make_unique<MainMenu>(tools_, item));
    } else if (is_fight()) {
        tools_.stage.repeat_fight();
    } else {
        tools_.display.clear_colours();
        tools_.stage.repeat_level();
    }
}

// The story can be taken up again at the level that was reached
void GameOver::end_story() {
    constexpr std::uint8_t no_reason = 255;
    constexpr std::uint8_t at_least = 2;
    constexpr std::uint8_t second_story = Save::last_of_first_story + 1;
    Save& save = tools_.saves.now();
    if (has_lives() && save.map_reason == for_story) tools_.saves.forget_place();
    save.map_reason = no_reason;
    save.unknown_1e = -1;
    if (has_lives() && save.lives < at_least) save.lives = at_least;
    tools_.stage.end_mode();
    save.level = std::min(save.progress.levels, second_story);
    save.level2 = static_cast<std::uint8_t>(save.progress.levels - save.level);
}

}  // namespace game
