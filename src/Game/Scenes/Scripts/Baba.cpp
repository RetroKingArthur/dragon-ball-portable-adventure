// Fortuneteller Baba, her fighters, and the man with the mask.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"

namespace game::story {
namespace {

void prepare_halo(StoryScene& scene) {
    const engine::Json table = scene.tools().assets.table("scenes/60");
    scene.tools().palettes.load_sprites(engine::read_colours(table["colours"]["halo"]), Halo::palette * 16);
}

void show_halo(StoryScene& scene, int ends) {
    scene.tools().random.next();  // the original draws one for each figure
    scene.show_figure(std::make_unique<Halo>(scene.tools(), scene.clock(), scene.figure_tiles(), ends));
}

StoryScript arrival() {
    StoryScript script = usual_scene("59", 12, 0,
                                     {{.before = turn_comes(0), .needs = single_shown, .clock_runs_on = true},
                                      {.before = turn_comes(0), .needs = always},
                                      {.before = turn_comes(2)},
                                      {.before = turn_comes(3), .clock_runs_on = true},
                                      {.before = turn_comes(3)},
                                      {.texts = 4, .before = turn_comes(4)},
                                      {.texts = 3, .before = turn_comes(5)},
                                      {.before = turn_comes(6), .then = turn_goes(5)},
                                      {}},
                                     begin_level<64>);
    script.clock_after_opening = 10;
    script.beside = look_around;
    return script;
}

StoryScript masked_man() {
    StoryScript script = usual_scene("60", 12, 14,
                                     {{.before = turn_comes(0), .gap = 20, .ends_when = single_shown, .clock_runs_on = true},
                                      {.same_text = true, .before = turn_comes(1)},
                                      {.before = turn_comes(4), .needs = [](const StoryPictures& pictures) { return turns_came<4>(pictures) && turn_shown(pictures); },
                                       .clock_runs_on = true},
                                      {.before = turn_comes(4), .clock_runs_on = true},
                                      {.before = turn_comes(4), .button_needs = both_turns_shown},
                                      {.before = turn_comes(5), .button_needs = both_turns_shown},
                                      {.texts = 2, .before = turn_comes(6), .button_needs = both_turns_shown},
                                      {.texts = 2, .before = turn_comes(7), .button_needs = both_turns_shown},
                                      {}},
                                     fight<6, 61>);
    script.room_for_figures = Halo::size;
    script.prepare = prepare_halo;
    script.arrival.shade = engine::Display::Shade::white;
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next == 1 ? no_turn_there(pictures) : turn_is_free(pictures); };
    script.turns.came = [](StoryScene& scene, int count) {
        if (count == 5) show_halo(scene, scene.pictures().in_turn.end(4) + 10);
    };
    return script;
}

StoryScript grandpa() {
    StoryScript script = usual_scene("61", 12, 24,
                                     {{.before = turn_comes(1)},
                                      {.texts = 2, .before = turn_comes(3)},
                                      {.before = turn_comes(4)},
                                      {.before = turn_comes(7), .needs = [](const StoryPictures& pictures) { return pictures.in_turn.count() == 6; }},
                                      {.texts = 2, .before = turn_comes(8)},
                                      {.texts = 2, .before = turn_comes(10), .clock_runs_on = true},
                                      {.event = crystal_ball, .before = turn_comes(10), .clock_runs_on = true},
                                      {.texts = 2, .before = turn_comes(10)},
                                      {}},
                                     [](const ScreenTools& tools) {
                                         constexpr int gohans_hat = 37;
                                         go_to_map(tools, 12, gohans_hat, Note::gohans_hat);
                                     });
    script.room_for_figures = Halo::size;
    script.prepare = prepare_halo;
    script.arrival.shade = engine::Display::Shade::white;
    script.turns.came = [](StoryScene& scene, int count) {
        constexpr int half_a_picture = -120;
        if (count == 2) {
            scene.tools().display.scroll_x(3, half_a_picture);
            show_halo(scene, scene.pictures().in_turn.start(5) + 28);
        } else if (count == 6) {
            scene.start_event(figures_melt(scene));
        }
    };
    return script;
}

}  // namespace

const StoryScript* find_baba(int scene) {
    static const StoryScript first = arrival();
    static const StoryScript second = masked_man();
    static const StoryScript third = grandpa();
    return scene == 59 ? &first : scene == 60 ? &second : scene == 61 ? &third : nullptr;
}

}  // namespace game::story
