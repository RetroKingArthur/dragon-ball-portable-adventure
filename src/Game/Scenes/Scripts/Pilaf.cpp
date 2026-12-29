// Pilaf has stolen the Dragonballs; and what becomes of his wish.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"

namespace game::story {
namespace {

using enum StoryScript::Opening;

StoryScript stolen_dragonballs() {
    return {
        .pictures = "33",
        .book = 5,
        .unused_room = 0x200,
        .room_for_figures = 0x460,
        .song = 22,
        .opening = {{picture}, {darkness}, {box}, {music}},
        .clock_waits_for_opening = false,
        .pictures_come_while_opening = true,
        .parts = {{.texts = 2, .before = turn_comes(0), .needs = always},
                  {.before = turn_comes(1)},
                  {.texts = 2, .before = turn_goes(1)},
                  {.before = turn_comes(2), .needs = always},
                  {.before = turn_comes(3)},
                  {}},
        .end = 5000,
        .singles = {.later = 1, .hold_up_others = false},
        .turns = {.may_come = [](const StoryPictures& pictures, int next) { return next % 2 == 1 ? no_turn_there(pictures) : no_turn_moves(pictures); },
                  .clear_effects = true},
        .closing = {.keeps_effects = true,
                    .stops_music = false,
                    .fades_music = 4,
                    .waits_for_pictures = true,
                    .shows_text = turn_shown,
                    .then = [](const ScreenTools& tools) { tools.stage.start_level(9); }},
    };
}

// Gas from both sides while the second and third text are read, on the right one text later
void prepare_gas(StoryScene& scene) {
    constexpr std::uint32_t room_of_wish = 0x460;
    const std::uint32_t tiles = scene.figure_tiles() + room_of_wish;
    show_clouds(scene, tiles, Clouds::Kind::gas_left, 1, 2);
    show_clouds(scene, tiles + Clouds::size, Clouds::Kind::gas_right, 2, 3);
}

StoryScript wish() {
    const auto usual = [](const StoryPictures& pictures) { return pictures.in_turn.shown() > 0; };  // none, or only the other one, moves
    const auto second_single = [](const StoryPictures& pictures) { return pictures.single.count() == 2 && single_shown(pictures); };
    return {
        .pictures = "35",
        .book = 5,
        .first_text = 18,
        .unused_room = 0x200,
        .room_for_figures = 0x460 + 2 * Clouds::size,
        .song = 22,
        .opening = {{picture}, {darkness}, {box}, {music}},
        .clock_waits_for_opening = false,
        .pictures_come_while_opening = true,
        .box_slides_in = false,
        .prepare = prepare_gas,
        .parts = {{.before = turn_goes(0), .gap = 150, .then = turn_goes(0) - 120, .needs = usual},
                  {.before = turn_goes(1), .gap = 150, .then = turn_goes(1) - 120, .needs = usual, .button_needs = turn_is_free, .shows_mark = turn_is_free},
                  {.before = turn_comes(2), .needs = always, .button_needs = no_turn_there, .shows_mark = no_turn_there},
                  {.before = goes(0), .gap = 70, .needs = usual, .fades_music = 4},
                  {.before = goes(1), .gap = 150, .needs = second_single},
                  {.event = quiet_moment, .clock_runs_on = true},
                  {.before = turn_goes(4), .needs = usual, .ends_with_song = 342},
                  {.event = shenron_comes, .then = comes(3), .ends_with_song = 26},
                  {.before = turn_comes(5), .needs = single_shown},
                  {.before = turn_comes(6), .needs = usual},
                  {.before = comes(5), .needs = usual, .clock_runs_on = true},
                  {.event = wish_falls, .before = turn_comes(7), .then = turn_goes(6) - 30},
                  {.before = turn_comes(7), .needs = [](const StoryPictures& pictures) { return pictures.single.count() > 5 && single_shown(pictures); }},
                  {.before = turn_goes(7), .needs = usual, .clock_runs_on = true, .fades_music = 4},
                  {.before = turn_comes(8), .needs = usual, .ends_with_song = 22},
                  {.before = turn_comes(10),
                   .needs = [](const StoryPictures& pictures) { return pictures.in_turn.count() > 9 && pictures.in_turn.shown() > 0; },
                   .clock_runs_on = true},
                  {.before = turn_comes(10), .needs = usual},
                  {.texts = 2, .before = turn_goes(8), .needs = usual, .clock_runs_on = true},
                  {.needs = usual, .sounds = {{.letters = 16, .sound = 912}, {.letters = 19, .sound = 218}}}},
        .end = 5000,
        .sounds = {{turn_goes(0), 207}, {turn_goes(1), 207}, {turn_goes(5), 206}},
        .always =
            [](StoryScene& scene) {
                if (scene.pictures().single.count() == 6) scene.tools().display.show_background(2, false);
            },
        .singles = {.later = 1, .hold_up_others = false},
        .turns = {.may_come =
                      [](const StoryPictures& pictures, int next) {
                          // These two are mixed. The single one has to be out of the dark before
                          const bool may_mix = single_shown(pictures);
                          if (next == 5) return may_mix && pictures.single.count() > 4;
                          if (next == 7) return may_mix && pictures.single.count() > 6;
                          return no_turn_moves(pictures);
                      },
                  .clear_effects = true},
        .closing = {.keeps_effects = true,
                    .stops_music = false,
                    .fades_music = 4,
                    .waits_for_pictures = true,
                    .shows_text = never,
                    .then = [](const ScreenTools& tools) { go_to_map(tools, 5); }},
    };
}

}  // namespace

const StoryScript* find_pilaf(int scene) {
    static const StoryScript first = stolen_dragonballs();
    static const StoryScript second = wish();
    return scene == 33 ? &first : scene == 35 ? &second : nullptr;
}

}  // namespace game::story
