#include "Game/Scenes/LastBlowFigures.hpp"

#include <algorithm>

namespace game {
namespace {

using engine::Colour;
using Shade = engine::Display::Shade;

constexpr Colour black = 0;
constexpr Colour white = 0xffff;
constexpr int slow = engine::Fade::usual_speed / 4;
constexpr int scene_never_ends = 5000;
constexpr const char* data_of_blow = "scenes/70-blow";

void colour_behind(const ScreenTools& tools, Colour colour) { tools.palettes.load_background({&colour, 1}, 0); }

}  // namespace

RisingGoku::RisingGoku(const ScreenTools& tools, SceneClock& clock, std::uint32_t tiles, std::shared_ptr<bool> gone)
    : tools_(tools), clock_(clock), gone_(std::move(gone)), fade_(tools.display), x_(136 * 256), y_(48 * 256), sky_y_(-64 * 256) {
    goku_.animation = {175, 0};
    goku_.place = tiles;
    goku_.priority = 3;
}

bool RisingGoku::step(const Input&) {
    if (state_ == State::load) {
        load();
        state_ = State::waits;
        return true;
    }
    if (state_ == State::into_white) {
        draw();
        move();
        if (!fade_.step()) return true;
        *gone_ = !clock_.skipped();
        return false;
    }
    go_on();
    draw();
    if (state_ != State::waits) move();
    if (!clock_.skipped()) clock_.set_time(0);
    if (state_ == State::begin_white) {
        fade_.begin_out(Shade::white, {.speed = slow});
        state_ = State::into_white;
    }
    return true;
}

void RisingGoku::load() {
    constexpr int background = 0;
    constexpr const char* sky = "016";
    tools_.display.scroll(background, 0, -sky_y_ / 256);
    tools_.animator.step(goku_);
    tools_.display.show_background(background, true);
    tools_.display.place(background, {.tiles = 1, .map = 14, .priority = 2});
    engine::Picture picture = tools_.assets.picture(sky);
    picture.colours.clear();
    tools_.display.show(picture, background, 0);
    const engine::Json data = tools_.assets.table(data_of_blow);
    tools_.palettes.load_background(engine::read_colours(data["colours"]["sky"]), 0);
    colour_behind(tools_, black);
}

void RisingGoku::go_on() {
    constexpr int only_behind = 0x20;  // layers
    constexpr int sound_comes = 15;
    constexpr int flies_away = 719;
    constexpr int waits = 30;
    switch (state_) {
    case State::waits:
        if (++time_ == sound_comes) tools_.sound.start(flies_away);
        if (time_ < waits) break;
        time_ = 0;
        state_ = State::begin_white_sky;
        break;
    case State::begin_white_sky:
        fade_.begin_out(Shade::white, {.speed = engine::Fade::usual_speed / 2, .layers = only_behind});
        state_ = State::white_sky;
        break;
    case State::white_sky:
        if (!fade_.step()) break;
        colour_behind(tools_, white);
        state_ = State::still_rises;
        break;
    case State::still_rises:
        if (++time_ > waits) state_ = State::begin_white;
        break;
    default:
        break;
    }
}

void RisingGoku::move() {
    constexpr int goal_x = 104 * 256;
    constexpr int sky_goal_x = 24 * 256;
    constexpr int sky_goal_y = -32 * 256;
    if (x_ > goal_x) x_ -= 64;
    if (y_ > 0) y_ -= 96;
    if (sky_x_ < sky_goal_x) sky_x_ += 48;
    if (sky_y_ < sky_goal_y) sky_y_ += 64;
    tools_.display.scroll(0, -(sky_x_ >> 8), -(sky_y_ >> 8));
}

void RisingGoku::draw() {
    goku_.x = static_cast<std::int16_t>(x_ >> 8);
    goku_.y = static_cast<std::int16_t>(y_ >> 8);
    tools_.animator.step(goku_);
    tools_.sprites.show(goku_);
}

namespace {

struct Place {
    int x;
    int y;
};
constexpr Place place_of_piccolo{122, 80};
constexpr Place place_of_last_explosion{120, 45};
// Each explosion has two places; which list and where it begins there
constexpr std::array<Place, 16> places_of_explosions{{{142, 53}, {109, 76}, {95, 24}, {131, 16}, {133, 64}, {94, 57}, {114, 11}, {126, 42},
                                                      {150, 64}, {95, 41}, {115, 90}, {139, 25}, {101, 71}, {143, 79}, {127, 35}, {98, 31}}};
constexpr std::array<std::size_t, 8> first_places{0, 1, 2, 6, 8, 9, 10, 14};
constexpr std::array<engine::AnimationName, 8> animations_of_explosions{{{69, 0}, {69, 0}, {69, 0}, {69, 2}, {72, 1}, {72, 1}, {72, 1}, {72, 2}}};

constexpr int explodes = 504;  // sounds
constexpr int bursts = 505;

}  // namespace

BlowFigure::BlowFigure(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, Kind kind, std::shared_ptr<const Cue> cue)
    : tools_(tools), clock_(clock), kind_(kind), cue_(std::move(cue)) {
    tools.random.next();  // the original takes one for each figure and does not use it here
    for (std::size_t i = 0; i < count(); ++i) {
        engine::Sprite& sprite = sprites_[i];
        sprite.place = tiles;
        sprite.priority = 3;
        switch (kind) {
        case Kind::piccolo:
            sprite.animation = {181, 0};
            sprite.order = 1;
            break;
        case Kind::explosions:
            sprite.animation = animations_of_explosions[i];
            sprite.palette = 1;
            sprite.keeps_tiles = i != 0;  // all have the same
            break;
        case Kind::last_explosion:
            sprite.animation = {75, 0};
            sprite.order = 2;
            sprite.palette = 1;
            break;
        }
    }
}

bool BlowFigure::step(const Input&) {
    if (loaded_ < count()) {
        tools_.animator.step(sprites_[loaded_++]);
        return true;
    }
    if (loaded_ == count()) {
        ++loaded_;
        if (kind_ == Kind::explosions) tools_.sound.start(explodes);
        if (kind_ == Kind::last_explosion) tools_.sound.start(bursts);
        return true;
    }
    ++time_;
    move();
    return draw() && clock_.time() <= scene_never_ends && !cue_->ends;
}

void BlowFigure::move() {
    const auto put = [this](std::size_t i, Place place) {
        sprites_[i].x = static_cast<std::int16_t>(place.x);
        sprites_[i].y = static_cast<std::int16_t>(place.y);
    };
    switch (kind_) {
    case Kind::piccolo:
        put(0, place_of_piccolo);
        if (cue_->shakes && time_ % 64 != 0) shake();
        break;
    case Kind::explosions:
        for (std::size_t i = 0; i < most; ++i) put(i, places_of_explosions[first_places[i] + places_[i]]);
        break;
    case Kind::last_explosion:
        put(0, place_of_last_explosion);
        break;
    }
}

void BlowFigure::shake() {
    constexpr std::array<Place, 6> away{{{-2, 0}, {0, -1}, {0, 0}, {-1, 0}, {-2, 1}, {-1, -1}}};
    sprites_[0].x = static_cast<std::int16_t>(sprites_[0].x + away[places_[0]].x);
    sprites_[0].y = static_cast<std::int16_t>(sprites_[0].y + away[places_[0]].y);
    places_[0] = (places_[0] + 1) % away.size();
}

bool BlowFigure::draw() {
    for (std::size_t i = 0; i < count(); ++i) {
        const bool goes_on = tools_.animator.step(sprites_[i]);
        tools_.sprites.show(sprites_[i], kind_ == Kind::explosions && i != 0);
        if (goes_on) continue;
        if (kind_ == Kind::last_explosion) return false;
        // Those with three in a list go to the same place in its second half
        const bool alone = i == 3 || i == 7;
        const std::size_t further = alone ? 1 : 3;
        places_[i] = places_[i] + further > further ? 0 : places_[i] + further;
        sprites_[i].running = {};
        if (kind_ == Kind::explosions && (i == 1 || i == 3)) tools_.sound.start(explodes);
    }
    return true;
}

}  // namespace game
