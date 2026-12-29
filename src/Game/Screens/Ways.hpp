#pragma once
// The ways from one screen, level or fight to the next.
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/Versus/FighterChoice.hpp"

namespace game {

struct Parts;

class Ways final : public Stage {
public:
    explicit Ways(Parts& parts) : parts_(parts) {}

    // What follows when something is over
    void show_title(engine::Display::Shade shade);
    void show_game_over();
    void show_result();
    // The other player of a match cannot be reached any more, whatever runs now
    void leave_match();

    void start(std::unique_ptr<Screen> screen) override;
    std::unique_ptr<Companion> open(std::unique_ptr<Screen> screen) override;
    std::unique_ptr<Companion> open(Scenery scenery) override;
    void go_to(Destination destination, int character) override;
    void start_scene(int number) override;
    void go_on_in_scene(int number) override;
    void start_story_fight(int next_scene) override;
    void repeat_fight() override;
    void repeat_level() override;
    void start_level(int level) override;
    void start_level_from_map(int level, int next_scene) override;
    void start_fight_from_map(int fight, bool is_story) override;
    void begin_match() override;
    void start_versus_fight() override;
    void start_survival() override;
    int map_place() const override;
    void set_map_place(int place) override;
    void forget_level() override;
    void start_story_small_game(int number, int next_scene) override;
    void show_note_and_map(Note note) override;
    void show_note_and_scene(Note note, int next_scene) override;
    void return_to_map() override;
    void open_map() override;
    void open_scene(int number) override;
    void open_level() override;
    void open_story_fight(Destination then) override;
    void show_note(Note note, std::shared_ptr<NoteCaller> caller) override;
    void show_note(Note note, std::function<void()> then) override;
    std::unique_ptr<EndingSky> open_sky() override;
    void end_all() override;
    void end_caller_and_all() override;
    void end_mode() override;
    void quit_to_main_menu() override;
    LevelStatus level_status() const override;
    void choose_character(int character) override;

private:
    class OwnCompanion;
    class Sky;

    std::function<void()> then_scene(int number);
    std::function<void()> then_map();
    void start_ending();
    void choose_fighters(FighterChoice::Mode mode);
    void choose_two();
    void after_story_fight();   // that began on the map
    void after_chosen_fight();  // the same, outside of the story

    Parts& parts_;
};

}  // namespace game
