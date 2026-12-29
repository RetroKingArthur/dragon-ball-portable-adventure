// The saved turtle's thanks: Master Roshi, Flying Nimbus and a Dragonball.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"

namespace game::story {
namespace {

void leave(const ScreenTools& tools) {
    Save& save = tools.saves.now();
    save.level = 1;
    if (save.progress.levels == 0)
        tools.stage.show_note_and_map(Note::flying_nimbus);
    else
        tools.stage.return_to_map();
}

}  // namespace

const StoryScript* find_kame_house(int scene) {
    using enum StoryScript::Opening;
    static const StoryScript script{
        .pictures = "28",
        .book = 1,
        .first_text = 8,
        .unused_room = 0x180,
        .room_for_figures = 0x780,
        .song = 22,
        .opening = {{darkness}, {picture}, {picture_in_turn}, {box}, {music}},
        .clock_waits_for_opening = false,
        .parts = {{.texts = 2, .before = turn_comes(0), .needs = always},
                  {.before = turn_comes(1), .needs = always, .clock_runs_on = true},
                  {.before = turn_comes(1)},
                  {.texts = 4, .before = turn_comes(3)},
                  {.before = turn_comes(4),
                   .needs = [](const StoryPictures& pictures) { return turns_came<4>(pictures) && both_turns_shown(pictures); },
                   .shows_mark = never,
                   .ends_after_complete = true,
                   .clock_runs_on = true},
                  {.same_text = true, .event = nimbus_comes, .before = turn_comes(4), .clock_runs_on = true},
                  {.same_text = true, .before = turn_comes(4), .shows_mark = figure_there},
                  {.before = turn_comes(5)},
                  {.before = turn_comes(6)},
                  {.texts = 2, .before = turn_comes(7)},
                  {.before = turn_comes(8)},
                  {.texts = 2, .before = turn_comes(9)},
                  {.before = turn_goes(9), .needs = always},
                  {.texts = 2, .needs = always}},
        .end = 3000,
        .backdrop = StoryScript::Backdrop::black,
        .turns = {.may_come = [](const StoryPictures&, int) { return true; }, .clear_effects = true},
        .closing = {.clears_effects = true, .then = leave},
    };
    return scene == 28 ? &script : nullptr;
}

}  // namespace game::story
