#include "Game/SmallGames/SmallGame.hpp"

#include <array>
#include <utility>

namespace game {
namespace {

using Shade = engine::Display::Shade;
constexpr int full = engine::Display::full;
constexpr int everything = engine::Display::everything;

constexpr int music = 42;
constexpr int hurry_jingle = 46;
constexpr int normal_pace = 256;
constexpr int fast_pace = 300;
constexpr int hurry_seconds = 20;

}  // namespace

SmallGame::SmallGame(const ScreenTools& tools, Arena& arena, const engine::Json& table, bool in_story, std::function<void()> next)
    : tools_(tools), arena_(arena), in_story_(in_story), next_(std::move(next)), board_(tools, table) {}

SmallGame::~SmallGame() { close(); }

void SmallGame::begin() {
    open_arena();
    tools_.sound.start(music);
}

bool SmallGame::step(const Input& input) {
    move_always();
    if (state_ >= State::story) return step_story();
    if (state_ >= State::enter_record) return step_ranking(input);
    return step_play(input);
}

bool SmallGame::step_play(const Input& input) {
    constexpr int dimming_steps = 30;
    switch (state_) {
    case State::fade_in:
        fade_in();
        break;
    case State::begin_wait:
        change_to(State::wait);
        break;
    case State::wait:
        if (arena_.counting_in()) break;
        go();
        state_ = State::begin_play;
        break;
    case State::begin_play:
        change_to(in_story_ ? State::story : State::play);
        break;
    case State::play:
        play();
        if (!tick() || seconds_ != hurry_seconds) break;
        hurry();
        tools_.sound.start(hurry_jingle);
        state_ = State::play_hurried;
        break;
    case State::play_hurried:
        play();
        if (tick() && seconds_ == 0) seconds_ = 1;  // it does not end before the jingle
        if (!jingle_is_over()) break;
        start_fast_music();
        state_ = State::play_fast;
        break;
    case State::play_fast:
        play();
        if (!tick() || seconds_ != 0) break;
        end_play();
        state_ = State::time_up;
        break;
    case State::time_up:
        time_is_up();
        change_to(State::time_stands);
        break;
    case State::time_stands:
        if (time_ < steps_after_time())
            ++time_;
        else if (has_ended())
            state_ = State::dim;
        break;
    case State::dim:
        arena_.remove_numbers();
        tools_.stage.start(std::make_unique<DarkerLevel>(tools_.display));
        player_order_ = arena_.player_order();
        dim();
        change_to(State::dimming);
        break;
    case State::dimming:
        if (++time_ >= dimming_steps) state_ = State::open_result;
        break;
    case State::open_result:
        open_result();
        change_to(State::show_result);
        break;
    case State::show_result:
        if (show_result(input)) state_ = State::enter_record;
        break;
    default:
        break;
    }
    return true;
}

bool SmallGame::step_ranking(const Input& input) {
    using engine::ColourFade;
    constexpr int fade_steps = 32;
    switch (state_) {
    case State::enter_record:
        place_ = enter_record();
        state_ = State::begin_ranking;
        break;
    case State::begin_ranking:
        state_ = State::begin_glow;
        break;
    case State::begin_glow:
        if (place_ != 0) begin_glow();
        state_ = State::show_ranking;
        break;
    case State::show_ranking:
        if (input.pressed.has(Action::confirm)) state_ = State::leave_ranking;
        draw_ranking_and_title();
        break;
    case State::leave_ranking: {
        if (place_ != 0) save_records();
        ColourFade& fade = tools_.fades.start(0, engine::ColourFades::Way::from_white);
        fade.sprite_palettes = fade.background_palettes = 0xffff;
        fade.kind = ColourFade::Kind::darker;
        fade.speed = 256;
        fade.position = 0;
        fade.level = 0;
        fade.target = ColourFade::full;
        change_to(State::fade_out);
        fade_music(2);
        draw_ranking_and_title();
        break;
    }
    case State::fade_out:
        if (++time_ >= fade_steps) {
            leave();
            return false;
        }
        draw_ranking_and_title();
        break;
    default:
        break;
    }
    return true;
}

bool SmallGame::step_story() {
    constexpr int before_music_fades = 60;
    constexpr int before_fade = 240;
    constexpr int fade_steps = 30;
    switch (state_) {
    case State::story:
        play();
        if (!should_hurry()) break;
        hurry();
        tools_.sound.start(hurry_jingle);
        state_ = State::story_hurried;
        break;
    case State::story_hurried:
        play();
        if (done()) {
            start_fast_music();
            end_play();
            state_ = State::clear;
        }
        if (!jingle_is_over()) break;
        start_fast_music();
        state_ = State::story_fast;
        break;
    case State::story_fast:
        play();
        if (!done()) break;
        end_play();
        state_ = State::clear;
        break;
    case State::clear:
        cleared_ = true;
        arena_.stop_player();
        end_story_play();
        change_to(State::cleared);
        break;
    case State::cleared:
        if (++time_ >= before_music_fades) state_ = State::fade_music;
        break;
    case State::fade_music:
        change_to(State::story_waits);
        fade_music(16);
        break;
    case State::story_waits:
        if (time_ < before_fade)
            ++time_;
        else if (has_ended())
            state_ = State::begin_story_fade;
        break;
    case State::begin_story_fade:
        tools_.display.shade_layers(Shade::black, everything, 0);
        change_to(State::story_fade_out);
        break;
    case State::story_fade_out:
        tools_.display.set_fade(++time_ * full / fade_steps);
        if (time_ < fade_steps) break;
        leave();
        return false;
    default:
        break;
    }
    return true;
}

void SmallGame::fade_in() {
    constexpr int by_screen_fade = -204;
    tools_.display.shade_layers(Shade::white, everything, full);
    if (!ready()) return;
    engine::ScreenFade& fade = tools_.fades.start(engine::ScreenFade::Way::from_white);
    fade.speed = by_screen_fade;
    fade.target = 0;
    fade.level = engine::ScreenFade::full;
    state_ = State::begin_wait;
}

bool SmallGame::tick() {
    constexpr int steps_in_second = 60;
    if (clock_stands() || ++steps_played_ % steps_in_second != 0) return false;
    --seconds_;
    return true;
}

void SmallGame::start_fast_music() { tools_.sound.player(0).set_pace(fast_pace); }
bool SmallGame::jingle_is_over() { return !tools_.sound.busy(hurry_jingle); }

void SmallGame::fade_music(int steps) {
    for (int player = 0; player < 4; ++player) tools_.sound.player(player).fade_out(steps);
}

// The place of the new result gets a palette of its own
void SmallGame::begin_glow() {
    std::array<engine::Colour, 16> colours{};
    constexpr int count = static_cast<int>(colours.size());
    const PaletteGlow::Setting setting = glow();
    for (int i = 0; i < count; ++i) colours[static_cast<std::size_t>(i)] = tools_.palettes.sprite_colour(setting.normal * count + i);
    tools_.palettes.load_sprites(colours, setting.palette * count);
    sprite("rank", place_ - 1).palette = setting.palette;
    glow_ = tools_.stage.open(std::make_unique<PaletteGlow>(tools_.palettes, setting));
}

void SmallGame::draw_ranking_and_title() {
    draw_ranking();
    board_.show(place_ == 1 ? "high_score" : "ranking");
}

void SmallGame::leave() {
    const bool was_story = in_story_;
    const ScreenTools& tools = tools_;
    tools.sound.player(0).set_pace(normal_pace);
    tools.sound.stop_player(0);
    arena_.free_level();
    tools.display.clear_colours();
    close();
    tools.stage.end_caller_and_all();
    if (place_ != 0)
        tools.stage.show_note(Note::saving, std::move(next_));
    else if (next_)
        next_();
    if (!was_story) tools.display.forget_calls_in_blank();
}

void SmallGame::close() {
    if (std::exchange(closed_, true)) return;
    glow_.reset();
    arena_.set_player_order(player_order_);
    board_.clear();
    tools_.display.clear_pictures();
    tools_.display.end_effect();
    arena_.close();
}

}  // namespace game
