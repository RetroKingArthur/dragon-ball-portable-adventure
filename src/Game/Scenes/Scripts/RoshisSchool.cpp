// Goku and Krillin learn from Master Roshi.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"

#include <map>

namespace game::story {
namespace {

StoryScript lesson_scene(const char* pictures, int first_text, std::vector<StoryScript::Part> parts, void (*then)(const ScreenTools&)) {
    StoryScript script = usual_scene(pictures, 6, first_text, std::move(parts), then);
    script.clock_after_opening = 0;
    script.box_speed = StoryScript::at_once;
    return script;
}

StoryScript krillin_arrives() {
    StoryScript script = lesson_scene("36", 0,
                                      {{.before = turn_comes(1)},
                                       {.before = turn_comes(2)},
                                       {.before = turn_comes(4)},
                                       {.before = turn_comes(5), .then = turn_goes(4)},
                                       {.before = turn_comes(7)},
                                       {}},
                                      go_on_with<37>);
    script.closing.speed = engine::Fade::usual_speed / 4;
    return script;
}

StoryScript find_the_rock() {
    StoryScript script = lesson_scene("37", 6, {{.before = turn_comes(1)}, {.texts = 5}}, begin_level<19>);
    script.arrival.speed = engine::Fade::usual_speed / 2;
    script.arrival.waits = 60;
    return script;
}

StoryScript break_the_rock() {
    StoryScript script = lesson_scene("38", 23,
                                      {{.before = turn_comes(1)},
                                       {.before = turn_comes(2), .clock_runs_on = true},
                                       {.before = turn_comes(2), .clock_runs_on = true},
                                       {.before = turn_comes(2), .clock_runs_on = true},
                                       {.before = turn_comes(2)},
                                       {}},
                                      [](const ScreenTools& tools) { tools.stage.start_story_small_game(2, 39); });
    script.beside = go_across;
    return script;
}

StoryScript broken() {
    StoryScript script = lesson_scene("39", 29, {{.before = turn_comes(1)}, {.before = turn_comes(2)}, {.before = turn_goes(1)}, {.texts = 2}}, go_on_with<85>);
    script.arrival.shade = engine::Display::Shade::white;
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next == 1 ? no_turn_there(pictures) : turn_is_free(pictures); };
    return script;
}

StoryScript to_the_tournament() {
    StoryScript script =
        lesson_scene("40", 34, {{.before = turn_comes(1)}, {.before = turn_comes(2)}, {.before = turn_goes(2), .clock_runs_on = true}, {}}, go_to_map<6>);
    script.arrival.shade = engine::Display::Shade::white;
    return script;
}

}  // namespace

const StoryScript* find_roshis_school(int scene) {
    static const std::map<int, StoryScript> scripts{
        {36, krillin_arrives()}, {37, find_the_rock()}, {38, break_the_rock()}, {39, broken()}, {40, to_the_tournament()}};
    const auto found = scripts.find(scene);
    return found == scripts.end() ? nullptr : &found->second;
}

}  // namespace game::story
