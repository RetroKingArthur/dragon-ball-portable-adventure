#pragma once
// Where screens live: they start and close each other here, and it knows the ways to the other parts of the game.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Core/Maths/Random.hpp"
#include "Engine/Renderer/Sprites/Animator.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Engine/Renderer/Fades/RunningFades.hpp"
#include "Engine/Renderer/Sprites/SpriteList.hpp"
#include "Engine/Renderer/Sprites/SpriteRoom.hpp"
#include "Engine/Audio/SoundMachine.hpp"
#include "Game/Saving/SavedGames.hpp"
#include "Game/Screens/Screen.hpp"
#include "Game/Texts/Dialog.hpp"

#include <cstdint>
#include <functional>
#include <memory>

namespace game {

class OwnWords;
class PageLetters;

// Something that runs beside a screen. It ends with this object, or by itself before.
class Companion {
public:
    Companion() = default;
    Companion(const Companion&) = delete;
    Companion& operator=(const Companion&) = delete;
    virtual ~Companion() = default;
    virtual bool running() const = 0;
};

// The moving picture behind the menus
enum class Scenery : std::uint8_t { title, save_slots, menu };

enum class Destination : std::uint8_t {
    intro,
    story_beginning,
    story_place,  // where the player was when the program ended, see SavedGames::place()
    story_map,
    level_choice,
    survival,
    versus,
    link_versus,
    first_small_game,
    second_small_game,
    boss_parade,
    small_fry,
    ending,
};

// What is said, over a black screen, when something can be used from now on. The numbers are those of the texts.
enum class Note : std::uint8_t {
    flying_nimbus = 0,
    jackies_wig = 1,
    hand_grenade = 2,
    gohans_hat = 3,
    shens_hat = 4,
    krillin = 5,
    black_nimbus = 8,
    ghost = 9,
    stages = 10,
    characters_in_extras = 12,
    hot_pot = 13,
    mechagoggles = 14,
    bosses = 15,
    sound_test = 16,
    saving = 17,  // the game is saved meanwhile; before that comes any note that is due
};

// Whoever shows a note and waits for it
class NoteCaller {
public:
    virtual ~NoteCaller() = default;
    virtual bool busy() const = 0;
    virtual void set_busy(bool busy) = 0;
};

class WaitingForNote final : public NoteCaller {
public:
    bool busy() const override { return busy_; }
    void set_busy(bool busy) override { busy_ = busy; }

private:
    bool busy_ = true;
};

// The land below the flight at the end of the story: a level in which nobody plays
class EndingSky {
public:
    EndingSky() = default;
    EndingSky(const EndingSky&) = delete;
    EndingSky& operator=(const EndingSky&) = delete;
    virtual ~EndingSky() = default;
    // It needs tiles for sprites: after everybody else has taken theirs
    virtual void begin() = 0;
    virtual void move() = 0;
    virtual void end() = 0;
};

// What the screen that Select opens in a level shows of it
struct LevelStatus {
    std::uint32_t points = 0;  // in tens
    int seconds = 0;           // that were left at its end
    int character = 0;
    bool character_can_change = false;
};

class Stage {
public:
    virtual ~Stage() = default;

    // Runs until it ends by itself
    virtual void start(std::unique_ptr<Screen> screen) = 0;
    virtual std::unique_ptr<Companion> open(std::unique_ptr<Screen> screen) = 0;
    virtual std::unique_ptr<Companion> open(Scenery scenery) = 0;

    // `character`: who plays the story
    virtual void go_to(Destination destination, int character = 0) = 0;
    // Ends everything that runs now
    virtual void start_scene(int number) = 0;
    // When the scene that runs has ended this one follows in its place, and nothing else ends
    virtual void go_on_in_scene(int number) = 0;
    // The one that is set in the saved game; when it is won, this scene follows
    virtual void start_story_fight(int next_scene) = 0;
    // Ends everything and begins the fight or the level again, after a life was lost
    virtual void repeat_fight() = 0;
    virtual void repeat_level() = 0;
    // Ends everything and begins a level of the story
    virtual void start_level(int level) = 0;
    // The same from the map of the world. `next_scene`: comes after the level, 0: none
    virtual void start_level_from_map(int level, int next_scene) = 0;
    // Ends everything. When it is won another fight can follow, see Game/WorldMap/FightsOnMap.hpp
    virtual void start_fight_from_map(int fight, bool is_story) = 0;
    // The choice of the fighters by two players, whose match has begun
    virtual void begin_match() = 0;
    // As it was set in the saved game. After it the fighters are chosen again.
    virtual void start_versus_fight() = 0;
    virtual void start_survival() = 0;
    // The place on the map where a level was chosen last
    virtual int map_place() const = 0;
    virtual void set_map_place(int place) = 0;
    // The scene that comes now does not belong to a level: after it the map opens without saving
    virtual void forget_level() = 0;
    // The first or the second one
    virtual void start_story_small_game(int number, int next_scene) = 0;
    // Ends everything. After the note the map of the world comes.
    virtual void show_note_and_map(Note note) = 0;
    virtual void show_note_and_scene(Note note, int next_scene) = 0;
    // Ends everything and shows the map again, as after a scene that has been seen before
    virtual void return_to_map() = 0;
    // Nothing else ends
    virtual void open_map() = 0;
    virtual void open_scene(int number) = 0;
    virtual void open_level() = 0;  // the one where the player goes now
    // The one that is set in the saved game. `then`: the map or the end
    virtual void open_story_fight(Destination then) = 0;
    // Beside what runs now. `caller` waits for its end
    virtual void show_note(Note note, std::shared_ptr<NoteCaller> caller) = 0;
    // `then` begins when it has been read
    virtual void show_note(Note note, std::function<void()> then) = 0;
    virtual std::unique_ptr<EndingSky> open_sky() = 0;
    virtual void end_all() = 0;
    // The same, but the screen that calls it ends before the others
    virtual void end_caller_and_all() = 0;
    // Neither the story nor anything else is played any more
    virtual void end_mode() = 0;
    // Out of a level or a fight of the story, which have ended. The story can go on from there
    virtual void quit_to_main_menu() = 0;
    virtual LevelStatus level_status() const = 0;
    virtual void choose_character(int character) = 0;
};

// Everything a screen works with
class NetworkPlay;
class PlayerChoices;
class SharedSteps;

struct ScreenTools {
    const engine::Assets& assets;
    engine::Display& display;
    engine::Palettes& palettes;
    engine::sound::SoundMachine& sound;
    const engine::Json& music;  // which songs play where, with the music that is chosen
    engine::Animator& animator;
    engine::SpriteList& sprites;
    engine::SpriteRoom& sprite_room;
    engine::RunningFades& fades;
    engine::Random& random;
    Texts& texts;
    SavedGames& saves;
    Stage& stage;
    // What the player can choose about the program. Never nullptr while the game runs
    PlayerChoices* const& choices;
    // The other player, if there is one, and the steps that are made together with him. The network is never nullptr either
    NetworkPlay* const& network;
    SharedSteps& shared;
    // For what the original does not have
    const OwnWords& words;
    const PageLetters& letters;
};

}  // namespace game
