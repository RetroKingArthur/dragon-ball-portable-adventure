#include "Game/Opening/Opening.hpp"

#include "Game/Opening/OpeningFigures.hpp"
#include "Game/Screens/TimedFade.hpp"

#include <algorithm>

namespace game {
namespace {

using Shade = engine::Display::Shade;

constexpr int song = 1;
constexpr int picture_sprites = 0x10;  // the layer of the sprites
constexpr std::size_t name = 9;               // DRAGON BALL
constexpr std::size_t stripes = 10;           // behind Flying Nimbus
constexpr int whole_picture = engine::Display::everything;

}  // namespace

Opening::Opening(const ScreenTools& tools) : tools_(tools) {}

// Two and two of them, quickly one after the other
std::vector<Opening::Cue> Opening::pairs() {
    using enum Cue::When;
    using enum Cue::Stops;
    return {
        {now, never,
         [](Opening& o) {
             constexpr engine::Display::Window::Seen nothing{.layers = 0, .effects = false};
             o.tools_.display.open_window({.left = 0, .top = 32, .right = 255, .bottom = 128, .inside = {}, .outside = nothing});
             for (const std::size_t picture : {0u, 1u, 2u}) o.show(picture);
             o.prepared_ = o.load(8);
         }},
        {at_moment, never, [](Opening& o) { o.turn(true, {0, 1}); }},
        {at_moment, never, [](Opening& o) { o.turn(false, {0, 1}); }},
        {at_moment, never,
         [](Opening& o) {
             o.turn(true, {0, 2});
             o.show(3);
         }},
        {at_moment, never, [](Opening& o) { o.turn(false, {0, 2}); }},
        {now, never, [](Opening& o) { o.show(4); }},
        {at_moment, never, [](Opening& o) { o.turn(true, {0, 3, 4}); }},
        {at_moment, never, [](Opening& o) { o.turn(false, {0, 3, 4}); }},
        {now, never, [](Opening& o) { o.clear_background_of(0); }},
        {now, never, [](Opening& o) { o.show(5); }},
        {at_moment, never, [](Opening& o) { o.turn(true, {5}); }},
        {at_moment, never, [](Opening& o) { o.turn(false, {5}); }},
        {now, never, [](Opening& o) { o.show(6); }},
        {at_moment, never, [](Opening& o) { o.turn(true, {6}); }},
        {at_moment, never, [](Opening& o) { o.turn(false, {6}); }},
        {now, never, [](Opening& o) { o.tools_.display.close_window(); }},
    };
}

// Two that come out of black and go again
std::vector<Opening::Cue> Opening::lone_ones() {
    using enum Cue::When;
    using enum Cue::Stops;
    return {
        {now, never, [](Opening& o) { o.show(7); }},
        {at_moment, at_button,
         [](Opening& o) {
             o.turn(true, {7});
             o.fade_in_until_next();
         }},
        {after_fade, at_button, [](Opening&) {}},
        {at_moment, at_button, [](Opening& o) { o.fade_out_until_next(); }},
        {now, at_button, [](Opening& o) { o.load_piece_of_next(); }},
        {now, at_button, [](Opening& o) { o.load_piece_of_next(); }},
        {now, at_button, [](Opening& o) { o.load_piece_of_next(); }},
        {now, at_button, [](Opening& o) { o.load_piece_of_next(); }},
        {now, at_button, [](Opening& o) { o.load_piece_of_next(); }},
        {now, at_button, [](Opening& o) { o.load_piece_of_next(); }},
        {when_dark, never, [](Opening& o) { o.turn(false, {7}); }},
        {at_moment, at_button,
         [](Opening& o) {
             o.prepared_.tiles.clear();
             o.show_loaded(8, o.prepared_);
             o.turn(true, {8});
             o.fade_in_until_next();
         }},
        {after_fade, at_button, [](Opening&) {}},
        {at_moment, at_button, [](Opening& o) { o.fade_out_until_next(); }},
        {when_dark, never, [](Opening& o) { o.turn(false, {8}); }},
        {now, at_button, [](Opening& o) { o.clear_background_of(8); }},
        {now, never, [](Opening& o) { o.clear_background_of(name); }},
    };
}

// The name, over which Flying Nimbus flies
std::vector<Opening::Cue> Opening::name_with_nimbus() {
    using enum Cue::When;
    using enum Cue::Stops;
    return {
        {now, never,
         [](Opening& o) {
             o.show(name);
             o.turn(true, {name});
         }},
        {now, never, [](Opening& o) { o.show(stripes); }},
        {at_moment, when_white,
         [](Opening& o) {
             o.fade(Shade::black, true, whole_picture & ~picture_sprites, o.clock_->left());
             ++o.clock_->next;
             o.nimbus_ = o.tools_.stage.open(std::make_unique<PassingNimbus>(o.tools_, o.cloud_, o.trail_, o.pictures_[name].background, o.clock_));
         }},
        {at_moment, when_white,
         [](Opening& o) {
             constexpr int steps = 40;
             o.fade(Shade::black, true, 1 << o.pictures_[stripes].background, steps);
             o.turn(true, {stripes});
         }},
    };
}

// Friends and enemies from both sides
std::vector<Opening::Cue> Opening::both_sides() {
    using enum Cue::When;
    using enum Cue::Stops;
    return {
        {now, never, [](Opening& o) { o.show(11); }},
        {now, never, [](Opening& o) { o.show(12); }},
        {at_moment, never, [](Opening& o) { o.slide_in(11); }},
        {at_moment, never, [](Opening&) {}},
        {at_moment, never, [](Opening& o) { o.turn(false, {11, 12}); }},
        {now, never, [](Opening& o) { o.show(13); }},
        {now, never, [](Opening& o) { o.show(14); }},
        {at_moment, never, [](Opening& o) { o.slide_in(13); }},
        {at_moment, never, [](Opening&) {}},
        {at_moment, when_white, [](Opening& o) { o.fade(Shade::black, false, whole_picture, o.clock_->left()); }},
        {at_moment, never, [](Opening& o) { o.turn(false, {5, 11, 12}); }},  // all backgrounds
    };
}

// The seven Dragon Balls
std::vector<Opening::Cue> Opening::dragon_balls() {
    using enum Cue::When;
    using enum Cue::Stops;
    return {
        {now, never, [](Opening& o) { o.nimbus_.reset(); }},
        {now, never,
         [](Opening& o) {
             o.tools_.display.begin_with_sprites(false);
             o.tools_.display.end_effect();
         }},
        {at_moment, never,
         [](Opening& o) { o.circle_ = o.tools_.stage.open(std::make_unique<BallCircle>(o.tools_, o.balls_, o.clock_, o.circle_bursts_)); }},
        {after_circle, never, [](Opening&) {}},
        {at_moment, at_button,
         [](Opening& o) { o.fade(Shade::white, false, whole_picture, o.clock_->left()); }},
        {after_fade, never, [](Opening& o) { o.skipping_->over = true; }},
    };
}

const std::vector<Opening::Cue>& Opening::cues() {
    static const std::vector<Cue> all = [] {
        std::vector<Cue> joined;
        for (const auto& part : {pairs(), lone_ones(), name_with_nimbus(), both_sides(), dragon_balls()}) joined.insert(joined.end(), part.begin(), part.end());
        return joined;
    }();
    return all;
}

void Opening::set_up() {
    const engine::Json data = tools_.assets.table("opening");
    for (const engine::Json& moment : data["times"].list()) clock_->moments.push_back(moment.whole());
    for (const engine::Json& entry : data["pictures"].list()) {
        const auto number = [&](const char* what) { return entry[what].whole(); };
        const auto& place = entry["place"].list();
        const engine::Json* comes = entry.find("comes");
        pictures_.push_back({entry["picture"].text(), number("background"), number("priority"), number("from_row"), number("to_row"), number("rows"),
                             entry["mirrored"].yes(), place.at(0).whole(), place.at(1).whole(), comes == nullptr ? 0 : comes->list().at(0).whole(),
                             comes == nullptr ? 0 : comes->list().at(1).whole()});
    }

    engine::Display& display = tools_.display;
    display.begin_with_sprites(false);
    for (const int background : {0, 1, 2}) display.place(background, {.tiles = background, .map = 30 - 2 * background, .priority = 0, .wide = true});
    for (const int background : {0, 1, 2, 3}) display.scroll(background, 0, 0);
    display.end_effect();
    display.clear_pictures();
    display.clear_colours();
    tools_.sound.stop_player(0);
    tools_.sound.start(song);
    tools_.sprite_room.open(engine::SpriteRoom::Size::everything);
    load_sprites(data["sprites"]);
}

void Opening::load_sprites(const engine::Json& list) {
    constexpr int order = 16;
    constexpr int off_the_screen = -64;
    std::vector<engine::Sprite> sprites;
    for (const engine::Json& look : list.list()) {
        engine::Sprite& sprite = sprites.emplace_back();
        sprite.animation = {static_cast<std::uint16_t>(look["animation"].whole()), static_cast<std::uint8_t>(look["variant"].whole())};
        sprite.palette = look["palette"].whole();
        sprite.order = order;
        sprite.place = tools_.sprite_room.take(look["tiles"].whole());
        sprite.x = sprite.y = off_the_screen;
        tools_.animator.step(sprite);
    }
    cloud_ = sprites.at(0);
    cloud_.mirrored = true;
    trail_ = sprites.at(1);
    trail_.order = order + 1;
    std::copy_n(sprites.begin() + 2, balls, balls_.begin());
}

engine::Picture Opening::load(std::size_t number) const {
    const Entry& entry = pictures_[number];
    engine::Picture picture = tools_.assets.picture(entry.picture);
    if (entry.mirrored) picture.mirror();
    if (entry.from_row != entry.to_row) picture.set_palette(entry.to_row);
    picture.keep_colours(entry.from_row, entry.rows);
    return picture;
}

void Opening::show(std::size_t number) { show_loaded(number, load(number)); }

void Opening::show_loaded(std::size_t number, const engine::Picture& picture) {
    const Entry& entry = pictures_[number];
    const int background = entry.background;
    tools_.display.place(background, {.tiles = background, .map = 30 - 2 * background, .priority = entry.priority, .wide = true});
    tools_.display.show(picture, background, entry.to_row);
    tools_.display.set_backdrop_black();
    tools_.display.scroll(background, entry.x, entry.y);
}

void Opening::turn(bool on, std::initializer_list<std::size_t> pictures) {
    for (const std::size_t picture : pictures) tools_.display.show_background(pictures_[picture].background, on);
}

// Even where the picture has no more tiles: what is left of the one before has to go
void Opening::load_piece_of_next() {
    constexpr std::size_t piece = 0x1000;
    constexpr std::size_t pieces = 6;
    prepared_.tiles.resize(pieces * piece);
    tools_.display.load_tiles(pictures_[8].background, std::span(prepared_.tiles).subspan(pieces_ * piece, piece), static_cast<int>(pieces_ * piece));
    ++pieces_;
}

void Opening::fade(Shade shade, bool in, int layers, int steps) {
    fade_ = tools_.stage.open(std::make_unique<TimedFade>(tools_.display, in ? TimedFade::Way::in : TimedFade::Way::out, steps, shade, layers));
    fading_ = Fading::yes;
}

void Opening::fade_in_until_next() {
    fade(Shade::black, true, whole_picture, clock_->left());
    ++clock_->next;
}

void Opening::fade_out_until_next() {
    fade(Shade::black, false, whole_picture, clock_->left());
    ++clock_->next;
}

// Two pictures, one from each side
void Opening::slide_in(std::size_t first) {
    for (const std::size_t i : {0u, 1u}) {
        const Entry& entry = pictures_[first + i];
        slides_[1 - i] = tools_.stage.open(std::make_unique<SlidingPicture>(tools_.display, entry.background, entry.comes_from, entry.comes_to, clock_->left()));
    }
    turn(true, {first, first + 1});
}

// A fade that has ended counts as running for one more step
void Opening::note_fades() {
    if (fading_ == Fading::just_ended)
        fading_ = Fading::no;
    else if (fading_ == Fading::yes && !fade_->running())
        fading_ = Fading::just_ended;
}

bool Opening::is_due(const Cue& cue) {
    if ((cue.stops == Cue::Stops::at_button && skip_) || (cue.stops == Cue::Stops::when_white && skipping_->white)) return false;
    switch (cue.when) {
    case Cue::When::now: return true;
    case Cue::When::at_moment: return clock_->take();
    case Cue::When::when_dark: return fading_ == Fading::just_ended;
    case Cue::When::after_fade: return fading_ == Fading::no;
    case Cue::When::after_circle: return *circle_bursts_;
    }
    return false;
}

void Opening::follow_cues() {
    if (cue_ == cues().size() || !is_due(cues()[cue_])) return;
    cues()[cue_++].act(*this);
}

bool Opening::step(const Input& input) {
    switch (state_) {
    case State::start:
        set_up();
        state_ = State::runs;
        break;
    case State::runs:
        ++clock_->time;
        ++tools_.saves.now().title_time;
        note_fades();
        if (!skip_ && (input.pressed.has(Action::confirm) || input.pressed.has(Action::back) || input.pressed.has(Action::pause)))
            skip_ = tools_.stage.open(std::make_unique<GoWhite>(tools_.display, skipping_));
        follow_cues();
        skipping_->can_begin = fading_ == Fading::no;
        if (skipping_->over) state_ = State::end;
        break;
    case State::end:
        ++tools_.saves.now().title_time;
        tools_.display.close_window();
        tools_.sprite_room.open(engine::SpriteRoom::Size::usual);
        return false;
    }
    return true;
}

}  // namespace game
