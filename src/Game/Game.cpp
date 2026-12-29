#include "Game/Game.hpp"

#include "Engine/Core/Maths/Sine.hpp"
#include "Game/Parts.hpp"
#include "Game/Saving/PlayClock.hpp"

#include <utility>

namespace game {

Parts::Parts(const engine::Assets& converted) : assets(converted) {
    graphics.prepared_display().maps_wait = [this] { return screens.maps_wait(); };
}

// First the screens: at their end they still need the others
Parts::~Parts() { screens.forget_all(); }

Input Parts::input() const {
    const auto actions = [&](engine::Buttons::Bits buttons) {
        Actions result;
        for (unsigned i = 0; i < static_cast<unsigned>(Action::count); ++i) result.set(static_cast<Action>(i), (buttons >> i & 1) != 0);
        return result;
    };
    return {actions(now.held), actions(now.pressed), actions(now.repeated), actions(now.released)};
}

Game::Game(const engine::Assets& assets) : parts_(std::make_unique<Parts>(assets)) {
    engine::sine_wave();  // made at its first use, which should not be in the middle of a level
}

Game::~Game() = default;

// --- The start

void Game::start() {
    forget_everything();
    begin();
}

void Game::restart_if_asked() {
    if (std::exchange(restart_, false)) start();
}

void Game::forget_everything() {
    Parts& all = *parts_;
    all.shared.forget();
    all.screens.forget_all();  // first: some still need the others at their end
    buttons_ = {};
    constexpr std::uint8_t never_written = 0xff;
    if (all.saves.bytes() == SavedBytes{}) all.saves.bytes().fill(never_written);
    all.saves.forget();
    all.graphics.reset();
    all.now = {};
    all.played = {};
    for (engine::SpriteBox& box : all.played.player.sprite.boxes) box = {.kind = 0};
    all.things.forget_all_made();
    all.contacts.forget_nearest();
    all.status.forget();
    all.small_games.forget();
    all.fight.forget();
    all.sound.open(all.sounds);
    all.sound.step();
    all.tasks.clear();
    all.fades.reset();
    all.player.reset();
}

// The first screen comes
void Game::begin() {
    constexpr std::uint8_t english = 2;
    constexpr std::uint8_t first_level = 1;
    Parts& all = *parts_;
    all.graphics.display().begin_with_sprites(true);
    all.graphics.display().clear();
    all.level_state() = {.place_mask = -1};
    all.level.reset();
    all.save().unlocks.new_level = first_level;
    all.screens.end_all();
    all.graphics.tiles().open(engine::SpriteRoom::Size::usual);
    all.sound.stop_all();

    SavedGames& saves = all.saves.games();
    const bool all_new = saves.open();
    for (int slot = SavedGames::slots - 1; slot >= 0; --slot) saves.new_game(slot);
    if (!all_new) saves.read_first();
    saves.read_settings();
    all.saves.known().settings.fill(all.save().settings & 1);
    all.save().language = english;
    all.screens.start(std::make_unique<PlayClock>(all.tools));
    all.save().title_time = 0;
    all.scenes.start(0, SceneThen::opening);
}

// --- A step

void Game::move(std::uint16_t buttons) {
    restart_if_asked();
    ++steps_;
    buttons_.step(buttons);
    stands_still_ = !share_step();
    if (stands_still_) return;
    // In a match those of the first player: whoever wants the other's too asks for them
    const engine::Buttons& used = parts_->shared.is_on() ? parts_->shared.buttons(0) : buttons_;
    StepState& now = parts_->now;
    now.held = used.held();
    now.pressed = used.pressed();
    now.released = used.released();
    now.repeated = used.repeated();
    if (now.pressed != 0 || now.paused) now.pause_is_wanted = false;
    parts_->tasks.run(now.pause_goes_on);
    if (!parts_->shared.is_checked()) return;
    engine::Checksum state;
    state.add(now.random);
    state.add(now.paused ? 1 : 0);
    parts_->fight.add_to(state);
    const FightChoice& fight = parts_->save().fight;
    for (const std::size_t side : {0u, 1u})
        for (const int value : {+fight.fighters[side], +fight.colours[side], +fight.health[side]}) state.add(value);
    state.add(fight.stage);
    state.add(fight.time);
    parts_->shared.check(state);
}

bool Game::share_step() {
    SharedSteps& shared = parts_->shared;
    if (!shared.is_on()) return true;
    constexpr auto pause = static_cast<engine::Buttons::Bits>(1u << static_cast<unsigned>(Action::pause));
    if (shared.waits_long() && (buttons_.pressed() & pause) != 0) parts_->network->leave();
    // Without the button: as if it was pressed, so that both machines pause in the same step
    StepState& now = parts_->now;
    const bool pauses = std::exchange(now.pause_is_wanted, false) && !now.paused && !now.pause_goes_on;
    if (shared.is_connected()) return shared.step(static_cast<engine::Buttons::Bits>(buttons_.held() | (pauses ? pause : 0)));
    parts_->ways.leave_match();
    return true;
}

void Game::prepare_picture() {
    using Pause = engine::SpriteList::Pause;
    if (!stands_still_) parts_->graphics.begin_lines();
    // Four buttons at once start the game again, as if it was switched off and on
    constexpr std::uint16_t start_again = 0x0f;
    if ((buttons_.held() & start_again) == start_again) {
        restart_ = true;
        return;
    }
    if (stands_still_) {  // the same picture again, and the music goes on
        parts_->graphics.repeat_lines();
        parts_->sound.step();
        return;
    }
    StepState& now = parts_->now;
    ++now.pictures_shown;
    parts_->graphics.show_step(now.pause_goes_on ? Pause::goes_on : now.paused ? Pause::begins : Pause::none);
    if (!now.paused) parts_->graphics.begin_step();
    now.pause_goes_on = now.paused;
    parts_->sound.step();
}

// --- What others want to know

engine::ShownPicture& Game::picture() { return parts_->graphics.shown(); }
engine::sound::SoundMachine& Game::sound() { return parts_->sound; }
SavedBytes& Game::saved() { return parts_->saves.bytes(); }
StoryPlaces& Game::places() { return parts_->saves.places(); }

void Game::show_buttons(const ButtonSigns& signs) {
    button_pictures_.show(signs, parts_->assets, parts_->texts.books(), parts_->graphics.sprite_data());
}

void Game::speak(const std::string& language) {
    parts_->graphics.sprite_data().load_again();
    parts_->texts.load_again();
    parts_->fight.load_words(parts_->assets);
    parts_->words.speak(language);
    button_pictures_.forget();
}

void Game::exchange_voices(engine::sound::SoundLibrary& voices) { parts_->sound.exchange(parts_->sounds, voices); }
void Game::exchange_music(const std::string& whose, engine::sound::SoundLibrary& music) {
    parts_->sound.exchange(parts_->sounds, music);
    parts_->music = parts_->assets.table("music/" + whose);
    parts_->fight.load_songs(parts_->music);
}
const engine::sound::SoundLibrary& Game::sounds() const { return parts_->sounds; }

void Game::ask_for_pause() { parts_->now.pause_is_wanted = is_played(); }

void Game::offer_choices(PlayerChoices& choices) { parts_->choices = &choices; }
void Game::offer_network(NetworkPlay& network) { parts_->network = &network; }
bool Game::waits_for_other() const { return parts_->shared.waits_long(); }

std::string Game::about_place() const {
    const StoryPlace* const place = parts_->saves.games().place();
    if (place == nullptr) return {};
    return "map " + std::to_string(place->level) + (place->talk != 0 ? " with scene " + std::to_string(place->talk) : " at entrance " + std::to_string(place->entrance)) + ", health " +
           std::to_string(place->health) + ", points " + std::to_string(place->points) + ", lives " + std::to_string(place->lives);
}

std::string Game::about_saved() const {
    constexpr int first_story = Save::last_of_first_story + 1;
    constexpr std::uint32_t steps_in_minute = 60 * 60;
    std::string text;
    for (int slot = 0; slot < SavedGames::slots; ++slot) {
        if (slot != 0) text += '\n';
        text += std::to_string(slot + 1) + ": ";
        const auto written = parts_->saves.games().written(slot);
        if (!written) {
            text += "empty";
            continue;
        }
        const int levels = written->levels;
        if (levels >= Save::all_levels)
            text += "everything finished";
        else
            text += levels < first_story ? "level " + std::to_string(levels + 1) : "Krillin, level " + std::to_string(levels - first_story + 1);
        const std::uint32_t minutes = written->play_time / steps_in_minute;
        text += ", " + std::to_string(minutes / 60) + (minutes % 60 < 10 ? ":0" : ":") + std::to_string(minutes % 60);
        if (written->is_in_level) text += ", on the way";
    }
    return text;
}

bool& Game::saved_changed() { return parts_->saved_changed; }
bool Game::is_played() const { return parts_->screens.is_played(); }

}  // namespace game
