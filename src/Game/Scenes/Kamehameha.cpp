#include "Game/Scenes/Kamehameha.hpp"

#include "Game/Scenes/Scripts/Scripts.hpp"

#include <array>

namespace game {
namespace {

constexpr int book = 4;
constexpr int first_word = 6;  // its text
constexpr int last_word = 4;   // HA!!
constexpr int voice = 313;
constexpr int background_of_pictures = 2;
constexpr int background_of_box = 1;
constexpr int layers_in_light = 0x2d;  // all but the box and the sprites
constexpr int blast_ends = 1280;
constexpr int at_once = engine::Fade::usual_speed * engine::Display::full;

constexpr std::array shake_x{3, -2, 1, -1, 2, -2, 1, -3, 3, 0};
constexpr std::array shake_y{-1, 2, 3, -3, 1, -2, -1, 3, -2, 0};
constexpr std::array flash_lasts{5, 3, 5, 4, 2, 3, 5, 2, 8, 2};

std::vector<TimedPicture> pictures_of_words(const ScreenTools& tools) {
    const engine::Json data = tools.assets.table("scenes/2-kamehameha");
    return read_pictures(data["pictures_in_turn"]);
}

std::vector<engine::Colour> flash_colours(const ScreenTools& tools) {
    const engine::Json data = tools.assets.table("scenes/2-kamehameha");
    return engine::read_colours(data["colours"]["flash"]);
}

// The stories before and after share the clock of the whole scene
class SameClock final : public SceneClock {
public:
    explicit SameClock(SceneClock& clock) : clock_(clock) {}
    int time() const override { return clock_.time(); }
    void set_time(int time) override { clock_.set_time(time); }
    bool skipped() const override { return clock_.skipped(); }

private:
    SceneClock& clock_;
};

}  // namespace

Kamehameha::Kamehameha(const ScreenTools& tools, SceneClock& clock, std::uint32_t tiles)
    : tools_(tools),
      clock_(clock),
      pictures_(tools, clock, pictures_of_words(tools), PictureTrack::Kind::in_turn),
      box_(tools, clock, book, tiles, TextBox::Mark::is_loaded),
      fade_(tools.display),
      flash_colours_(flash_colours(tools)),
      flash_time_(flash_lasts[0]) {}

bool Kamehameha::step(const Input& input) {
    switch (state_) {
    case State::start: start(); break;
    case State::from_white:
        show_picture(false);
        if (fade_.step()) begin_from_dark();
        break;
    case State::word_appears: appear(); break;
    case State::light_grows: grow(input); break;
    case State::light_fades: fade_away(input); break;
    case State::next_word: next_word(input); break;
    case State::last_picture: show_last_picture(input); break;
    case State::shout: shout(); break;
    case State::blast_begins: begin_blast(input); break;
    case State::blast: blast(input); break;
    case State::begin_white: begin_white(); break;
    case State::into_white: return go_into_white();
    case State::leave: leave(); break;
    case State::leaving: box_.draw(false); return fade_.step();
    }
    return false;
}

bool Kamehameha::is_skipped() {
    if (clock_.skipped()) state_ = State::leave;
    return clock_.skipped();
}

void Kamehameha::leave() {
    box_.draw(false);
    fade_.begin_out(engine::Display::Shade::black);
    state_ = State::leaving;
}

void Kamehameha::start() {
    tools_.display.show_background(0, false);
    begin_word();
    pictures_.show_next();
    fade_.begin_in(engine::Display::Shade::white);
    state_ = State::from_white;
}

void Kamehameha::begin_word() {
    box_.begin(first_word + word_);
    box_.silence();
}

void Kamehameha::begin_from_dark() {
    fade_.begin_in(engine::Display::Shade::black, {.layers = layers_in_light});
    state_ = State::light_grows;
}

void Kamehameha::go_on_reading(const Input& input) {
    box_.step(input);
    box_.draw(false);
}

void Kamehameha::make_backdrop_black() {
    static constexpr engine::Colour black[]{0};
    tools_.palettes.load_background(black, 0);
}

void Kamehameha::show_picture(bool on) { tools_.display.show_background(background_of_pictures, on); }

// Once out of the dark without the picture, and once more with it
void Kamehameha::appear() {
    show_picture(false);
    if (is_skipped()) return;
    if (still_dark_-- > 0 || !fade_.step()) return make_backdrop_black();
    begin_word();
    begin_from_dark();
}

void Kamehameha::grow(const Input& input) {
    const bool has_picture = word_ != last_word - 1;
    if (has_picture) show_picture(true);
    go_on_reading(input);
    if (is_skipped()) return;
    if (!fade_.step()) return make_backdrop_black();
    fade_.begin_out(engine::Display::Shade::black, {.layers = layers_in_light});
    state_ = State::light_fades;
}

void Kamehameha::fade_away(const Input& input) {
    const bool dark = fade_.step();
    if (dark) show_picture(false);
    if (dark && pictures_.is_time(-2)) {
        state_ = State::next_word;
        return;
    }
    go_on_reading(input);
    if (!is_skipped()) make_backdrop_black();
}

void Kamehameha::next_word(const Input& input) {
    go_on_reading(input);
    if (is_skipped()) return;
    const bool all_but_last = ++word_ == last_word;
    // The fourth word comes before its picture is due, and at once
    const bool has_picture = word_ != last_word - 1;
    if (has_picture) pictures_.show_next();
    show_picture(false);
    fade_.begin_in(engine::Display::Shade::black, {.speed = has_picture ? engine::Fade::usual_speed : at_once, .layers = layers_in_light});
    still_dark_ = has_picture ? 1 : 0;
    state_ = all_but_last ? State::last_picture : State::word_appears;
}

// The fourth word stays a little longer, in front of nothing
void Kamehameha::show_last_picture(const Input& input) {
    constexpr int stays = 40;
    show_picture(false);
    go_on_reading(input);
    if (is_skipped()) return;
    if (still_dark_-- <= 0 && fade_.step() && ++waited_ > stays) state_ = State::shout;
    make_backdrop_black();
}

void Kamehameha::shout() {
    tools_.sound.start(voice);
    begin_word();
    state_ = State::blast_begins;
}

void Kamehameha::begin_blast(const Input& input) {
    go_on_reading(input);
    if (is_skipped()) return;
    fade_.begin_in(engine::Display::Shade::black, {.speed = at_once, .layers = layers_in_light});
    show_picture(false);
    state_ = State::blast;
}

void Kamehameha::blast(const Input& input) {
    go_on_reading(input);
    if (is_skipped()) return;
    shake();
    flash();
    show_picture(true);
    const bool was_dark = tools_.display.fade() != 0;
    fade_.step();
    if (clock_.time() >= blast_ends)
        state_ = State::begin_white;
    else if (!was_dark)
        make_backdrop_black();
}

void Kamehameha::begin_white() {
    hold_clock();
    box_.draw(false);
    fade_.begin_out(engine::Display::Shade::white, {.speed = engine::Fade::usual_speed / 4});
    shake();
    flash();
    state_ = State::into_white;
}

bool Kamehameha::go_into_white() {
    hold_clock();
    box_.draw(false);
    if (is_skipped()) return false;
    shake();
    flash();
    if (!fade_.step()) return false;
    clock_.set_time(blast_ends);
    tools_.display.begin_with_sprites(false);
    return true;
}

void Kamehameha::hold_clock() {
    if (clock_.time() > blast_ends && !clock_.skipped()) clock_.set_time(blast_ends - 2);
}

void Kamehameha::shake() {
    constexpr int place_of_box = -96;
    const int x = shake_x[shake_];
    const int y = shake_y[shake_];
    tools_.display.scroll(background_of_box, x, y + place_of_box);
    tools_.display.scroll(background_of_pictures, x, y);
    box_.shift_letters(-x, -y);
    shake_ = (shake_ + 1) % shake_x.size();
}

void Kamehameha::flash() {
    if (++flash_time_ < flash_lasts[flash_]) return;
    flash_time_ = 0;
    flash_ = (flash_ + 1) % flash_lasts.size();
    if (flash_ % 2 == 1)
        pictures_.load_colours(pictures_.count() - 1);
    else
        tools_.palettes.load_background(flash_colours_, 0);
}

KamehamehaScene::KamehamehaScene(const ScreenTools& tools, std::unique_ptr<SceneClock> clock, std::uint32_t tiles)
    : tools_(tools),
      clock_(std::move(clock)),
      before_(std::make_unique<StoryScene>(tools, std::make_unique<SameClock>(*clock_), story::before_kamehameha(), tiles)),
      kamehameha_(std::make_unique<Kamehameha>(tools, *clock_, tiles + unused_room)),
      after_(std::make_unique<StoryScene>(tools, std::make_unique<SameClock>(*clock_), story::after_kamehameha(), tiles)) {}

bool KamehamehaScene::step(const Input& input) {
    constexpr int pause = 60;
    switch (act_) {
    case Act::before:
        if (before_->step(input)) return true;
        if (clock_->skipped()) return end();
        before_->take_pictures_away();
        act_ = Act::kamehameha;
        [[fallthrough]];
    case Act::kamehameha:
        if (!kamehameha_->step(input)) return true;
        kamehameha_.reset();
        act_ = clock_->skipped() ? Act::end : Act::pause;
        return true;
    case Act::pause:
        if (pause_++ < pause) return true;
        act_ = Act::after;
        [[fallthrough]];
    case Act::after:
        if (after_->step(input)) return true;
        break;
    case Act::end: break;
    }
    return end();
}

bool KamehamehaScene::end() {
    constexpr int next_scene = 84;
    tools_.display.clear_effects();
    tools_.stage.start_scene(next_scene);
    return false;
}

}  // namespace game
