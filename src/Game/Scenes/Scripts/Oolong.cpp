// Oolong, who can change his shape, and Yamcha in the desert.
#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"

namespace game::story {
namespace {

// Smoke hides him when he changes into Goku's opponent, and again when he flies away
void prepare_smoke(StoryScene& scene) {
    show_clouds(scene, scene.figure_tiles(), Clouds::Kind::smoke, 4, 4);
    show_clouds(scene, scene.figure_tiles() + Clouds::size, Clouds::Kind::smoke, 8, 8);
}

StoryScript he_changes() {
    constexpr int magic = 400;
    StoryScript script = usual_scene("29", 2, 0,
                                     {{.before = turn_comes(0), .needs = always},
                                      {.before = turn_comes(1), .needs = always, .clock_runs_on = true},
                                      {.before = turn_comes(1), .needs = always},
                                      {.before = turn_comes(3), .ends_with_song = magic},
                                      {.before = turn_goes(3), .lasts = 50, .clock_runs_on = true},
                                      {.before = turn_goes(3), .clock_runs_on = true},
                                      {.before = turn_goes(3), .clock_runs_on = true},
                                      {.before = turn_goes(3), .ends_with_song = magic},
                                      {.before = turn_goes(4), .shows_mark = never, .pressed_every = 60},
                                      {.before = turn_goes(5)},
                                      {.needs = no_turn_there}},
                                     go_on_with<30>);
    script.clock_after_opening = 0;
    script.room_for_figures = 2 * Clouds::size;
    script.prepare = prepare_smoke;
    return script;
}

StoryScript he_gives_up() {
    return usual_scene("31", 2, 13,
                       {{.before = turn_comes(1)},
                        {.texts = 3, .before = turn_comes(2)},
                        {.texts = 2, .before = turn_comes(3)},
                        {.before = turn_goes(3)},
                        {.texts = 2, .needs = always}},
                       go_to_map<2>);
}

StoryScript yamcha_ran_away() {
    StoryScript script = usual_scene("32", 3, 9,
                                     {{.texts = 2, .before = turn_comes(1)},
                                      {.before = turn_comes(2), .clock_runs_on = true},
                                      {.before = turn_comes(2), .gap = 80},
                                      {.gap = 100}},
                                     go_to_map<3>);
    script.closing.speed = engine::Fade::usual_speed / 2;
    return script;
}

}  // namespace

const StoryScript* find_oolong(int scene) {
    static const StoryScript first = he_changes();
    static const StoryScript second = he_gives_up();
    static const StoryScript yamcha = yamcha_ran_away();
    return scene == 29 ? &first : scene == 31 ? &second : scene == 32 ? &yamcha : nullptr;
}

}  // namespace game::story
