// Snow has found Goku in the ice; and the farewell after General White.
#include "Game/Scenes/Scripts/Scripts.hpp"

namespace game::story {
namespace {

StoryScript found_in_the_snow() {
    const auto both = [](const StoryPictures& pictures) { return turns_came<3>(pictures) && both_turns_shown(pictures); };
    StoryScript script = usual_scene("41", 8, 0,
                                     {{.before = turn_comes(0), .gap = 20, .needs = single_shown, .clock_runs_on = true},
                                      {.texts = 2, .before = turn_comes(0), .gap = 20, .needs = always},
                                      {.before = turn_comes(1)},
                                      {.texts = 2, .before = turn_comes(2)},
                                      {.before = turn_goes(2), .clock_runs_on = true},
                                      {.before = turn_goes(2), .needs = both, .clock_runs_on = true},
                                      {.texts = 2, .before = turn_goes(2)},
                                      {.texts = 4, .before = turn_comes(3), .then = comes(2), .needs = always},
                                      {.needs = single_shown},
                                      {}},
                                     begin_level<26>);
    script.clock_after_opening = 200;
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return turn_is_free(pictures) && (next < 3 || pictures.single.count() > 1); };
    return script;
}

StoryScript farewell() {
    StoryScript script = usual_scene("46", 8, 29,
                                     {{.before = turn_comes(0), .needs = single_shown, .clock_runs_on = true},
                                      {.before = turn_comes(0), .needs = always},
                                      {.before = turn_comes(1)},
                                      {.before = turn_goes(1), .clock_runs_on = true},
                                      {.before = turn_goes(1), .sounds = {{.letters = 13, .sound = 912}, {.letters = 18, .sound = 218}}},
                                      {.needs = always},
                                      {}},
                                     go_to_map<8>);
    script.clock_after_opening = 30;
    // Flying Nimbus was called in the text before. The original lets its sound end.
    script.closing.skip_waits = {.text = 34, .steps = 80};
    return script;
}

}  // namespace

const StoryScript* find_jingle_village(int scene) {
    static const StoryScript first = found_in_the_snow();
    static const StoryScript last = farewell();
    return scene == 41 ? &first : scene == 46 ? &last : nullptr;
}

}  // namespace game::story
