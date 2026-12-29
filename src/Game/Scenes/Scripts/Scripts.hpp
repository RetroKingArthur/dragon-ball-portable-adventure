#pragma once
// The scripts of all scenes, by the number of the scene.
#include "Game/Scenes/StoryScript.hpp"

namespace game::story {

// nullptr: this scene has none
const StoryScript* find_script(int scene);

// Where the numbers belong to a part of the story
const StoryScript* find_beginning(int scene);
const StoryScript* find_kame_house(int scene);
const StoryScript* find_fire_mountain(int scene);
// Before the Kamehameha and after it
const StoryScript& before_kamehameha();
const StoryScript& after_kamehameha();
const StoryScript* find_land_of_korin(int scene);
const StoryScript* find_oolong(int scene);
const StoryScript* find_roshis_school(int scene);
const StoryScript* find_jingle_village(int scene);
const StoryScript* find_baba(int scene);
const StoryScript* find_red_ribbon(int scene);
const StoryScript* find_king_piccolo(int scene);
const StoryScript* find_tournament(int scene);
const StoryScript* find_pilaf(int scene);
const StoryScript* find_lesson(int scene);

// Most scenes with one speaker on each side open in the same way. What is left out here is set by the scene.
StoryScript usual_scene(const char* pictures, int book, int first_text, std::vector<StoryScript::Part> parts, void (*then)(const ScreenTools&));

void make_backdrop_black(StoryScene& scene);

// What often follows a scene
template <int scene>
void go_on_with(const ScreenTools& tools) {
    tools.stage.start_scene(scene);
}
template <int level>
void begin_level(const ScreenTools& tools) {
    tools.stage.start_level(level);
}
template <int number, int next_scene>
void fight(const ScreenTools& tools) {
    tools.saves.now().fight.story_fight = number;
    tools.stage.start_story_fight(next_scene);
}
// The game is saved, and on the map of the world this level is the next one
void go_to_map(const ScreenTools& tools, int level);
template <int level>
void go_to_map(const ScreenTools& tools) {
    go_to_map(tools, level);
}
// The same, with a note the first time that this thing of the collection is won
void go_to_map(const ScreenTools& tools, int level, int thing, Note note);
// Whether this is the first time
bool wins(const ScreenTools& tools, int level, int thing);

}  // namespace game::story
