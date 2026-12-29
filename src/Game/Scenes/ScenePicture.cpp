#include "Game/Scenes/ScenePicture.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace game {
namespace {

using engine::Display;

constexpr int full = 16;
constexpr int band = 10;  // lines

// Speeds are in 1/256
int in_parts(int whole) { return whole * 256; }
int rounded_down(int parts) { return parts >> 8; }

// From the picture alone to what is behind it alone. The unsteady steps in the middle are the original's.
constexpr std::array<Display::Mix, full + 1> mixes{{{31, 0}, {15, 1}, {14, 2}, {13, 3}, {12, 4}, {11, 5}, {10, 6}, {9, 8}, {8, 9},
                                                    {7, 10}, {6, 11}, {5, 11}, {4, 12}, {3, 13}, {2, 14}, {1, 15}, {0, 31}}};

bool slides(ScenePicture::Way way) { return way >= ScenePicture::Way::slide_right; }

// A part of the picture from its upper left corner. Some pictures are 30 tiles wide and shown with 32: then a row goes on with the start of the next one,
// and the last row with two tiles by chance, because in the original the size of the picture lies behind its map. They are seen when the screen shakes.
engine::Picture part_of(engine::Picture picture, int columns, int rows, bool mirrored) {
    constexpr int mirror_tile = 0x400;
    picture.map.push_back(static_cast<std::uint16_t>(picture.width));
    picture.map.push_back(static_cast<std::uint16_t>(picture.height));
    std::vector<std::uint16_t> map;
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < columns; ++x) {
            const int cell = picture.map.at(static_cast<std::size_t>(y * picture.width + (mirrored ? columns - 1 - x : x)));
            map.push_back(static_cast<std::uint16_t>(mirrored ? cell ^ mirror_tile : cell));
        }
    picture.map = std::move(map);
    picture.width = columns;
    picture.height = rows;
    picture.colours.clear();  // the scene chooses them
    return picture;
}

}  // namespace

Display::Mix ScenePicture::mix(int sixteenths) { return mixes[static_cast<std::size_t>(sixteenths)]; }

ScenePicture::ScenePicture(const engine::Assets& assets, engine::Display& display, std::unique_ptr<Scene> scene, Look look)
    : assets_(assets), display_(display), scene_(std::move(scene)), look_(std::move(look)) {
    scene_->picture_is(Status::moving);
}

bool ScenePicture::step(const Input&) {
    const bool may_stop = state_ != State::coming && state_ != State::going;
    if (may_stop && scene_->skipped()) {
        scene_->picture_is(Status::gone);
        return false;
    }
    switch (state_) {
    case State::start:
        begin_coming();
        state_ = State::load;
        break;
    case State::load:
        show_picture();
        state_ = look_.coming.way == Way::at_once ? State::shown : State::coming;
        scene_->picture_is(state_ == State::shown ? Status::shown : Status::moving);
        break;
    case State::coming:
        display_.show_background(look_.background, true);
        value_ -= look_.coming.speed;
        if (come()) {
            scene_->picture_is(Status::shown);
            state_ = State::shown;
        }
        break;
    case State::shown:
        if (look_.coming.way == Way::lines_up) come();
        if (scene_->time() < going_begins()) break;
        if (look_.going.way == Way::at_once) {
            state_ = State::end;
            break;
        }
        begin_going();
        scene_->picture_is(Status::moving);
        state_ = State::going;
        break;
    case State::going:
        if (scene_->skipped()) look_.hides_background = true;
        value_ += look_.going.speed;
        if (go()) {
            if (look_.hides_background) display_.show_background(look_.background, false);
            state_ = State::end;
        }
        break;
    case State::end:
        if (look_.coming.way == Way::lines_up) show_bands(0, 0, 0, 0);  // for the last step without an effect
        if (look_.hides_background) display_.show_background(look_.background, false);
        scene_->picture_is(Status::gone);
        return false;
    }
    return true;
}

void ScenePicture::show_picture() {
    display_.place(look_.background, look_.place);
    display_.show(part_of(assets_.picture(look_.picture), look_.columns, look_.rows, look_.mirrored), look_.background, 0);
    display_.show_background(look_.background, true);
}

void ScenePicture::begin_coming() {
    const Move& move = look_.coming;
    value_ = in_parts(full);
    if (move.way == Way::shade)
        display_.begin_fade(move.from != 0 ? Display::Shade::white : Display::Shade::black, full, look_.effect_layers, look_.keeps_effects);
    else if (move.way == Way::mix || move.way == Way::lines_up)
        display_.begin_mix(look_.effect_layers, Display::everything & ~(1 << look_.background), mix(full), look_.keeps_effects);
    else if (slides(move.way)) {
        slide_to(move.way, move.from);
        value_ = in_parts(move.from);
    }
}

void ScenePicture::begin_going() {
    const Move& move = look_.going;
    value_ = 0;
    if (move.way == Way::shade)
        display_.begin_fade(move.from != 0 ? Display::Shade::white : Display::Shade::black, 0, look_.effect_layers, look_.keeps_effects);
    else if (!slides(move.way))
        display_.begin_mix(look_.effect_layers, Display::everything & ~(1 << look_.background), mix(0), look_.keeps_effects);
    else {
        slide_to(move.way, move.from);
        value_ = in_parts(move.from);
    }
}

// True when it is there
bool ScenePicture::come() {
    const Move& move = look_.coming;
    const int now = rounded_down(value_);
    switch (move.way) {
    case Way::at_once:
        break;
    case Way::shade:
        if (display_.fade() <= move.to) return true;  // two pictures share one fade, and the other one was faster
        display_.set_fade(std::max(now, move.to));
        return now <= move.to;
    case Way::mix:
        display_.set_mix(mix(std::max(now, move.to)));
        return now <= move.to;
    case Way::lines_up:
        show_bands(now * band, full, std::min(full, full + now), -1);
        return now <= move.to - full;
    default:
        return slide(move, now, -1);
    }
    return true;
}

// True when it is gone
bool ScenePicture::go() {
    const Move& move = look_.going;
    const int now = rounded_down(value_);
    switch (move.way) {
    case Way::shade:
        if (display_.fade() >= move.to) return true;
        display_.set_fade(std::min(now, move.to));
        return now >= move.to;
    case Way::mix:
        display_.set_mix(mix(std::min(now, move.to)));
        return now >= move.to;
    case Way::lines_up:
        show_bands(Display::lines - now * band, 0, std::max(0, now - full), 1);
        return now >= move.to + full;
    case Way::lines_down:
        show_bands((now - full) * band, full, std::min(now, full), -1);
        return now >= move.to + full;
    default:
        return slide(move, now, 1);
    }
}

void ScenePicture::slide_to(Way way, int place) {
    if (way == Way::slide_up || way == Way::slide_down)
        display_.scroll_y(look_.background, -place);
    else
        display_.scroll_x(look_.background, -place);
}

// `now` goes from the first place up or down, as `along` says, whichever way the picture moves. True when it would go too far.
bool ScenePicture::slide(const Move& move, int now, int along) {
    const int direction = move.way == Way::slide_right || move.way == Way::slide_down ? 1 : -1;
    const int place = direction == along ? now : 2 * move.from - now;
    const bool arrived = (place - move.to) * direction > 0;
    slide_to(move.way, arrived ? move.to : place);
    return arrived;
}

// How far the picture is mixed with what is behind it, for each line, in bands of ten lines: the same down to the line `border`, from there on each band
// changes by one more sixteenth.
void ScenePicture::show_bands(int border, int above, int below, int change) {
    std::array<Display::Mix, Display::lines> lines{};
    int strength = below;
    int next = 0;
    for (int line = 0; line < Display::lines; ++line) {
        if (line < border) {
            lines[static_cast<std::size_t>(line)] = mix(above);
            next = line;
            continue;
        }
        lines[static_cast<std::size_t>(line)] = mix(strength);
        if (line >= next) {
            strength = std::clamp(strength + change, 0, full);
            next += band;
        }
    }
    display_.set_mix_by_line(lines);
}

// So early that it is gone at its end. A mistake of the original: how the picture came decides how long its going is taken to be.
int ScenePicture::going_begins() const {
    const Move& move = look_.going;
    if (move.speed == 0) return look_.end;
    const int way = slides(look_.coming.way) ? std::abs(move.from - move.to) : full;
    return look_.end - in_parts(way) / move.speed - 2;
}

}  // namespace game
