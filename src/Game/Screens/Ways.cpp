#include "Game/Screens/Ways.hpp"

#include "Game/Ending/Ending.hpp"
#include "Game/Ending/FlightSky.hpp"
#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Menus/Main/Title.hpp"
#include "Game/Outcome/GameOver.hpp"
#include "Game/Outcome/ResultScreen.hpp"
#include "Game/Network/LostConnection.hpp"
#include "Game/Network/NetworkScreen.hpp"
#include "Game/Parts.hpp"
#include "Game/Screens/NoteScreen.hpp"
#include "Game/Versus/FightersOfTwo.hpp"
#include "Game/WorldMap/FightsOnMap.hpp"
#include "Game/WorldMap/WorldMap.hpp"

namespace game {

// The end of a screen that was closed, or that has gone with the whole game, must not end what has its place now
class Ways::OwnCompanion final : public Companion {
public:
    OwnCompanion(Parts& parts, engine::TaskId task) : parts_(parts), task_(task), screen_(parts.screens.number_of(task)) {}
    ~OwnCompanion() override {
        if (running()) parts_.tasks.end(task_);
    }
    bool running() const override { return screen_ != 0 && parts_.screens.number_of(task_) == screen_; }

private:
    Parts& parts_;
    engine::TaskId task_;
    int screen_;
};

class Ways::Sky final : public EndingSky {
public:
    explicit Sky(Parts& parts) : parts_(parts), sky_(parts.graphics.display(), parts.level.level(), parts.level.things()) {
        parts_.level.forget();
    }
    void begin() override {
        sky_.begin();
    }
    void move() override {
        sky_.move();
    }
    void end() override {
        sky_.end();
    }

private:
    Parts& parts_;
    FlightSky sky_;
};

// --- What follows

std::function<void()> Ways::then_scene(int number) {
    return [this, number] { parts_.scenes.start(number); };
}

std::function<void()> Ways::then_map() {
    return [this] { open_map(); };
}

void Ways::show_title(engine::Display::Shade shade) { start(std::make_unique<Title>(parts_.tools, shade)); }

void Ways::show_game_over() {
    using Lost = GameOver::Lost;
    const LevelState::Mode& mode = parts_.level_state().mode;
    start(std::make_unique<GameOver>(parts_.tools, mode.boss_parade ? Lost::boss_parade : mode.small_fry ? Lost::small_fry : Lost::level));
}

void Ways::show_result() {
    using After = ResultScreen::After;
    const LevelState::Mode& mode = parts_.level_state().mode;
    start(std::make_unique<ResultScreen>(parts_.tools, mode.boss_parade ? After::boss_parade : mode.small_fry ? After::small_fry : After::survival));
}

void Ways::start_ending() {
    parts_.level.forget_things();
    start(std::make_unique<Ending>(parts_.tools, parts_.player_state().character == 1 ? Ending::Hero::krillin : Ending::Hero::goku));
}

void Ways::choose_fighters(FighterChoice::Mode mode) { start(std::make_unique<FighterChoice>(parts_.tools, mode)); }

void Ways::after_story_fight() {
    const AfterFight what = game::after_story_fight(parts_.save());
    if (what == AfterFight::map) open_map();
    if (what != AfterFight::next_fight) return;
    ++parts_.save().fight.story_fight;
    parts_.fight.start_story([this] { after_story_fight(); });
}

void Ways::after_chosen_fight() {
    const AfterFight what = game::after_chosen_fight(parts_.save());
    if (what == AfterFight::map) open_map();
    if (what != AfterFight::next_fight) return;
    ++parts_.save().fight.story_fight;
    parts_.fight.start_story([this] { after_chosen_fight(); });
}

// --- Screens

void Ways::start(std::unique_ptr<Screen> screen) { parts_.screens.start(std::move(screen)); }
std::unique_ptr<Companion> Ways::open(std::unique_ptr<Screen> screen) { return std::make_unique<OwnCompanion>(parts_, parts_.screens.start(std::move(screen))); }

std::unique_ptr<Companion> Ways::open(Scenery scenery) {
    return open(std::make_unique<MovingBackground>(parts_.tools, parts_.menu_levels, parts_.level.level(), parts_.level.things(), scenery));
}

void Ways::show_note(Note note, std::shared_ptr<NoteCaller> caller) {
    parts_.level_state().scene_skipped = 0;
    start(std::make_unique<NoteScreen>(parts_.tools, note, std::move(caller), nullptr));
}

void Ways::show_note(Note note, std::function<void()> then) {
    parts_.level_state().scene_skipped = 0;
    start(std::make_unique<NoteScreen>(parts_.tools, note, nullptr, std::move(then)));
}

std::unique_ptr<EndingSky> Ways::open_sky() { return std::make_unique<Sky>(parts_); }
void Ways::end_all() { parts_.screens.end_all(); }
void Ways::end_caller_and_all() { parts_.screens.end_all(RunningScreens::First::caller); }

void Ways::go_to(Destination destination, int character) {
    const auto back_to_extras = [this] {
        constexpr int extras = 5;
        start(std::make_unique<MainMenu>(parts_.tools, extras));
    };
    using enum Destination;
    switch (destination) {
    case ending:
        end_all();
        start_ending();
        break;
    case intro:
        parts_.scenes.start(0, SceneThen::opening);
        break;
    case story_beginning:
        parts_.level.start_game(GameKind::story);
        parts_.scenes.start(1);
        break;
    case story_place:
        if (const StoryPlace* const place = parts_.saves.games().place(); place != nullptr) parts_.level.go_on_at(StoryPlace(*place));
        break;
    case story_map:
        parts_.level.start_game(GameKind::story);
        choose_character(character);
        open_map();
        break;
    case level_choice:
        parts_.level.start_game(GameKind::chosen_level);
        set_map_place(0);
        open_map();
        break;
    case versus:
        choose_fighters(FighterChoice::Mode::versus);
        break;
    case survival:
        choose_fighters(FighterChoice::Mode::survival);
        break;
    case link_versus:
        start(std::make_unique<NetworkScreen>(parts_.tools, NetworkScreen::First::ways));
        break;
    case first_small_game:
        parts_.level_state().mode = {.chosen_level = true, .catch_korin = true};
        parts_.small_games.start(SmallGameKind::catch_korin, back_to_extras);
        break;
    case second_small_game:
        parts_.level_state().mode = {.chosen_level = true, .rock_crushing = true};
        parts_.small_games.start(SmallGameKind::rock_crushing, back_to_extras);
        break;
    case boss_parade:
        parts_.level.start_game(GameKind::boss_parade);
        parts_.level.begin_from_black();
        break;
    case small_fry:
        parts_.level.start_game(GameKind::small_fry);
        parts_.level.begin_from_black();
        break;
    }
}

// --- Scenes and the map

void Ways::start_scene(int number) {
    end_all();
    parts_.scenes.start(number);
}

void Ways::go_on_in_scene(int number) { parts_.scenes.go_on_in(number); }
void Ways::open_scene(int number) { parts_.scenes.start(number); }

void Ways::open_map() {
    const int character = parts_.player_state().character;
    const Journey journey = parts_.save().map_reason != 0 ? Journey::free : character == 1 ? Journey::krillin : Journey::goku;
    parts_.level.forget_things();
    start(std::make_unique<WorldMap>(parts_.tools, journey));
}

void Ways::return_to_map() {
    const bool no_level = parts_.player_state().level == -1;
    end_all();
    parts_.save().map_start = 1;
    if (no_level)
        show_note(Note::saving, then_map());
    else
        open_map();
}

void Ways::show_note_and_map(Note note) {
    end_all();
    show_note(note, [this] {
        parts_.save().map_start = 1;
        open_map();
    });
}

void Ways::show_note_and_scene(Note note, int next_scene) {
    end_all();
    show_note(note, then_scene(next_scene));
}

int Ways::map_place() const { return parts_.played.map_place; }
void Ways::set_map_place(int place) { parts_.played.map_place = static_cast<std::uint8_t>(place); }

// --- Fights

void Ways::start_story_fight(int next_scene) {
    end_all();
    parts_.fight.start_story(then_scene(next_scene));
}

void Ways::repeat_fight() {
    end_caller_and_all();
    parts_.fight.start_story();
    parts_.graphics.display().forget_calls_in_blank();
}

void Ways::start_fight_from_map(int fight, bool is_story) {
    end_all();
    parts_.save().fight.story_fight = static_cast<std::int16_t>(fight);
    if (is_story) return parts_.fight.start_story([this] { after_story_fight(); });
    choose_character(0);
    parts_.fight.start_story([this] { after_chosen_fight(); });
}

void Ways::open_story_fight(Destination then) {
    if (then == Destination::ending)
        parts_.fight.start_story([this] { start_ending(); });
    else
        parts_.fight.start_story(then_map());
}

void Ways::choose_two() { start(std::make_unique<FightersOfTwo>(parts_.tools)); }

void Ways::begin_match() {
    parts_.fight.forget();  // what the last one has left behind is not the same on both machines
    parts_.shared.begin();
    choose_two();
}

void Ways::leave_match() {
    end_all();
    parts_.fight.forget();
    parts_.now.paused = parts_.now.pause_goes_on = false;
    parts_.shared.end();
    parts_.sound.stop_all();
    engine::Display& display = parts_.graphics.display();
    display.forget_calls_in_blank();
    display.stop_effect();
    display.begin_with_sprites(true);
    display.clear();
    if (parts_.network->ending() == NetworkPlay::Ending::silent)
        start(std::make_unique<LostConnection>(parts_.tools));
    else
        start(std::make_unique<NetworkScreen>(parts_.tools, NetworkScreen::First::ways));
}

void Ways::start_versus_fight() {
    if (parts_.shared.is_on()) return parts_.fight.start_match(parts_.shared.own_side(), [this] { choose_two(); });
    parts_.fight.start_versus([this] { choose_fighters(FighterChoice::Mode::versus); });
}

void Ways::start_survival() { parts_.fight.start_survival(); }

// --- Levels and small games

void Ways::repeat_level() {
    parts_.player_state().flags.guards = false;
    parts_.player_state().more().has_left = true;
    end_caller_and_all();
    parts_.fades.start(engine::ScreenFade::Way::from_white);
    parts_.level.begin();
    parts_.graphics.display().forget_calls_in_blank();
}

void Ways::start_level(int level) {
    end_all();
    parts_.player_state().level = static_cast<std::int16_t>(level);
    parts_.level.begin_from_black();
}

void Ways::start_level_from_map(int level, int next_scene) {
    end_all();
    parts_.player_state().level = static_cast<std::int16_t>(level);
    parts_.player_state().next_scene = static_cast<std::uint8_t>(next_scene);
    parts_.level_state().begin_again();
    parts_.fades.start(engine::ScreenFade::Way::from_white);
    parts_.level.begin();
}

void Ways::open_level() { parts_.level.begin(); }
void Ways::forget_level() { parts_.player_state().level = 0; }

void Ways::start_story_small_game(int number, int next_scene) {
    end_all();
    LevelState::Mode& mode = parts_.level_state().mode;
    mode.story = true;
    mode.chosen_level = false;
    if (number == 1)
        mode.catch_korin = true;
    else
        mode.rock_crushing = true;
    parts_.small_games.start(number == 1 ? SmallGameKind::catch_korin : SmallGameKind::rock_crushing, then_scene(next_scene));
}

void Ways::end_mode() {
    LevelState::Mode& mode = parts_.level_state().mode;
    mode.story = mode.chosen_level = mode.unused_2 = mode.catch_korin = mode.rock_crushing = mode.boss_parade = mode.small_fry = false;
}

void Ways::quit_to_main_menu() {
    const auto item = parts_.level_state().mode.chosen_level ? MainMenu::Item::level_choice : MainMenu::Item::story;
    parts_.level.forget_things();
    end_mode();
    start(std::make_unique<MainMenu>(parts_.tools, static_cast<int>(item)));
}

LevelStatus Ways::level_status() const {
    const PlayerState& player = parts_.played.player;
    return {.points = static_cast<std::uint32_t>(player.points),
            .seconds = player.seconds_left,
            .character = player.character,
            .character_can_change = !parts_.played.state.mode.story && !parts_.played.state.flags.flies};
}

void Ways::choose_character(int character) { parts_.player_state().character = static_cast<std::uint8_t>(character); }

}  // namespace game
