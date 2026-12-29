#include "Game/Versus/VersusScreen.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Versus/FighterPicture.hpp"
#include "Game/Versus/VersusName.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr std::array sides{Side::left, Side::right};
constexpr std::uint32_t tiles_of_name = 74 * 32;
constexpr int top_edge = 15;
constexpr int bottom_edge = 143;
constexpr int appears = 115;  // a sound

}  // namespace

VersusScreen::VersusScreen(const ScreenTools& tools)
    : tools_(tools), looks_(read_fighter_looks(tools.assets)), sprites_(tools), fade_(tools.display), stripes_(tools), sign_(tools) {
    const FightChoice& fight = tools.saves.now().fight;
    for (std::size_t i = 0; i < contestants_.size(); ++i)
        contestants_[i] = {.fighter = place_of_fighter(looks_, fight.fighters[i]), .other_colours = fight.colours[i] != 0};
}

void VersusScreen::begin() {
    tools_.display.begin_with_sprites(true);
    tools_.palettes.load_background(MenuLayout(tools_.assets, "main-menu").colours("background"), 0);
}

bool VersusScreen::step(const Input& input) {
    const bool is_moving = state_ >= State::begin_fade_in && state_ <= State::wait;
    const bool sign_is_seen = state_ >= State::flash_up && state_ <= State::fade_out;
    if (is_moving) stripes_.move();
    if (is_moving && state_ != State::open) sign_.move();
    if (state_ > State::begin_fade_in && state_ < State::leave) stripes_.draw();
    if (sign_is_seen) sign_.draw();

    switch (state_) {
    case State::load:
        load();
        state_ = State::begin_fade_in;
        break;
    case State::begin_fade_in:
        fade_.begin_in(engine::Display::Shade::black);
        tools_.display.set_backdrop_black();
        tools_.sound.player(0).fade_out(2);
        state_ = State::fade_in;
        break;
    case State::fade_in:
        if (!fade_.step()) break;
        tools_.display.show_lines(top_, bottom_, engine::Display::Effects::nowhere);
        state_ = State::open;
        break;
    case State::open:
        open();
        break;
    case State::flash_up:
        if (!sign_.has_landed()) break;
        flash(2);
        if (tools_.display.fade() < engine::Display::full) break;
        tools_.sound.start(appears);
        names_are_seen_ = true;
        state_ = State::flash_down;
        break;
    case State::flash_down:
        flash(-2);
        if (tools_.display.fade() == 0) state_ = State::wait;
        break;
    case State::wait: {
        constexpr int enough = 90;
        if (input.repeated.has(Action::confirm) || ++time_ >= enough)
            state_ = State::begin_fade_out;
        else
            place_pictures();
        break;
    }
    case State::begin_fade_out:
        fade_.begin_out(engine::Display::Shade::black);
        tools_.display.show_lines(top_, bottom_, engine::Display::Effects::inside);
        state_ = State::fade_out;
        break;
    case State::fade_out:
        if (!fade_.step()) break;
        for (auto& name : names_) name.reset();
        for (auto& picture : pictures_) picture.reset();
        state_ = State::leave;
        break;
    case State::leave:
        tools_.stage.start_versus_fight();
        return false;
    }
    return true;
}

void VersusScreen::load() {
    constexpr int palette = 2;
    const MenuLayout layout(tools_.assets, "versus");
    stripes_.load(sprites_, layout);
    sign_.load(sprites_, layout);
    constexpr int first_colour = 48;
    tools_.palettes.load_sprites(layout.colours("sprites"), first_colour);

    engine::Picture picture = tools_.assets.picture("114");
    picture.keep_colours(palette, 1);
    tools_.display.show_background(0, true);
    tools_.display.place(0, {.tiles = 0, .map = 14, .priority = 3});
    tools_.display.show(picture, 0, palette);
}

// The black borders come in, then the fighters and their names
void VersusScreen::open() {
    constexpr int speed = 3;
    constexpr int names_come = 15;
    if (time_ > 1) {
        top_ = std::min(top_ + speed, top_edge);
        bottom_ = std::max(bottom_ - speed, bottom_edge);
    }
    if (time_ == 0) add_pictures();
    if (time_ == names_come) add_names();
    tools_.display.show_lines(top_, bottom_, engine::Display::Effects::nowhere);
    place_pictures();
    if (++time_ <= names_come || top_ != top_edge || bottom_ != bottom_edge) return;
    time_ = 0;
    tools_.display.shade_layers(engine::Display::Shade::white, engine::Display::everything, 0);
    tools_.display.show_lines(top_, bottom_, engine::Display::Effects::everywhere);
    state_ = State::flash_up;
}

void VersusScreen::add_pictures() {
    const std::uint32_t tiles = sprites_.place() + 2 * tiles_of_name;
    for (std::size_t i = 0; i < pictures_.size(); ++i)
        pictures_[i] = tools_.stage.open(std::make_unique<FighterPicture>(tools_, looks_, sides[i], contestants_[i], tiles));
}

void VersusScreen::add_names() {
    for (std::size_t i = 0; i < names_.size(); ++i)
        names_[i] = tools_.stage.open(std::make_unique<VersusName>(tools_, looks_[contestants_[i].fighter], sides[i], names_are_seen_,
                                                                   sprites_.place() + static_cast<std::uint32_t>(i) * tiles_of_name));
}

void VersusScreen::flash(int by) { tools_.display.set_fade(std::clamp(tools_.display.fade() + by, 0, engine::Display::full)); }

void VersusScreen::place_pictures() {
    constexpr int left_background = 2;
    constexpr int right_background = 3;
    tools_.display.scroll_y(left_background, -15);
    tools_.display.scroll_y(right_background, -47);
    tools_.display.set_backdrop_black();
}

void VersusScreen::Stripes::move() {
    constexpr int speeds[kinds][count]{{8, 10, 12, 8, 12}, {16, 14, 10, 12, 14}, {18, 22, 24, 20, 18}};
    constexpr int starts[count]{340, 300, 400, 350, 280};
    constexpr int ends[count]{-100, -90, -120, -180, -70};
    for (std::size_t kind = 0; kind < kinds; ++kind)
        for (std::size_t i = 0; i < count; ++i) {
            int& x = x_[kind][i];
            x -= speeds[kind][i];
            if (x < ends[i]) x = starts[i];
        }
}

void VersusScreen::Stripes::draw() {
    constexpr int y[kinds][count]{{68, 72, 77, 85, 88}, {48, 59, 63, 103, 93}, {40, 50, 95, 120, 110}};
    for (std::size_t i = 0; i < count; ++i)
        for (std::size_t kind = 0; kind < kinds; ++kind) {
            looks_[kind].priority = 2;
            looks_[kind].x = static_cast<std::int16_t>(x_[kind][i]);
            looks_[kind].y = static_cast<std::int16_t>(y[kind][i]);
            tools_.sprites.show(looks_[kind]);
        }
}

void VersusScreen::Sign::load(MenuSprites& sprites, const MenuLayout& layout) {
    constexpr int matrix = 1;
    look_ = sprites.add(layout.sprite("sign"));
    look_.turned = look_.double_area = true;
    look_.matrix = matrix;
}

void VersusScreen::Sign::move() {
    constexpr int normal = 0x10000;
    constexpr int speed = 0x860;
    constexpr int steps_to_shake = 20;
    if (state_ == State::falls) {
        scale_ = std::max(scale_ - speed, normal);
        if (scale_ == normal) state_ = State::shakes;
    } else if (state_ == State::shakes) {
        if (++time_ == steps_to_shake)
            state_ = State::stands;
        else if (time_ % 2 != 0)
            ++shake_;
    }
}

void VersusScreen::Sign::draw() {
    constexpr int x = 120;
    constexpr int y = 80;
    constexpr std::array<int, 8> shifts{-2, 1, -4, 3, -1, 4, 0, 1};
    look_.x = x;
    look_.y = y;
    if (state_ == State::shakes) {
        look_.x = static_cast<std::int16_t>(x + shifts[static_cast<std::size_t>(shake_ & 7)]);
        look_.y = static_cast<std::int16_t>(y - shifts[static_cast<std::size_t>((9 - shake_) & 7)]);
    }
    const int scale = scale_ >> 8;
    tools_.sprites.turn(look_, {.angle = 0, .scale_x = scale, .scale_y = scale, .x = look_.x, .y = look_.y}, engine::sine_wave());
    tools_.sprites.show(look_);
}

}  // namespace game
