// Goku against the Red Ribbon Army: in the cave under the sea, and at the end of the army.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"

namespace game::story {
namespace {

// The bottom of the tiles for the stones is used by the mark of the text box in the scenes without stones
constexpr std::uint32_t unused_in_cave = 0x180;

StoryScript followed_into_cave() {
    return {
        .pictures = "47",
        .book = 9,
        .unused_room = unused_in_cave,
        .room_for_figures = FallingStones::size,
        .song = 22,
        .clock_waits_for_opening = false,
        .clock_after_opening = 30,
        .arrival = {.holds_clock = true},
        .parts = {{.before = turn_comes(0), .needs = single_shown, .clock_runs_on = true},
                  {.before = turn_comes(0), .needs = always},
                  {.before = turn_comes(1), .gap = 30, .needs = always, .clock_runs_on = true},
                  {.before = turn_comes(1), .gap = 30, .needs = always, .ends_with_song = 23},
                  {.before = turn_comes(3), .then = turn_comes(2), .ends_when = turn_shown, .reads_until_end = true},
                  {.same_text = true, .before = turn_comes(3), .needs = turns_came<3>},
                  {.before = turn_comes(4), .needs = turns_came<4>, .clock_runs_on = true},
                  {.before = turn_comes(4), .clock_runs_on = true},
                  {.before = turn_comes(4)},
                  {.needs = turns_came<5>},
                  {}},
        .end = 5000,
        .beside = distant_blasts,
        .singles = {.later = 1},
        .turns = {.later = 1, .may_come = [](const StoryPictures& pictures, int next) { return next == 2 ? no_turn_there(pictures) : no_turn_moves(pictures); }},
        .closing = {.draws_text_twice = true, .clears_effects = true, .then = begin_level<34>},
    };
}

StoryScript cave_falls_in() {
    return {
        .pictures = "50",
        .book = 9,
        .first_text = 18,
        .unused_room = unused_in_cave,
        .room_for_figures = FallingStones::size,
        .song = 23,
        .clock_waits_for_opening = false,
        .clock_after_opening = 100,
        .parts = {{.texts = 2, .before = turn_goes(0), .clock_runs_on = true},
                  {.event = cave_collapses, .before = turn_comes(1), .then = goes(0)},
                  {.before = turn_comes(1), .clock_runs_on = true},
                  {.before = turn_comes(1), .clock_runs_on = true},
                  {.before = turn_comes(1), .needs = always},
                  {.before = turn_comes(2)},
                  {.before = turn_comes(3)},
                  {.before = turn_comes(4), .needs = turns_came<4>},
                  {.before = turn_comes(5), .needs = turns_came<5>},
                  {.needs = turns_came<6>}},
        .end = 5000,
        .beside = shaking_ground,
        .singles = {.later = 1},
        .turns = {.later = 1},
        .closing = {.draws_text_twice = true, .clears_effects = true, .then = go_to_map<9>},
    };
}

// What both scenes at the headquarters have in common
StoryScript at_headquarters(const char* pictures, int first_text, int song, std::vector<StoryScript::Part> parts, void (*then)(const ScreenTools&)) {
    using enum StoryScript::Opening;
    return {
        .pictures = pictures,
        .book = 11,
        .first_text = first_text,
        .unused_room = 0x200,
        .song = song,
        .opening = {{low_box}, {darkness, picture}, {picture_in_turn, music}},
        .clock_waits_for_opening = false,
        .clock_after_opening = 100,
        .parts = std::move(parts),
        .end = 5000,
        .hides_text = [](const StoryPictures& pictures) { return pictures.in_turn.count() == 4 && pictures.in_turn.there() == 1 && turn_shown(pictures); },
        .singles = {.later = 1},
        .closing = {.then = then},
    };
}

StoryScript end_of_commander() {
    constexpr int shot = 610;
    constexpr int armour = 206;
    StoryScript script = at_headquarters("57", 2, 23,
                                         {{.before = turn_comes(1)},
                                          {.texts = 3, .before = turn_goes(0), .clock_runs_on = true},
                                          {.before = turn_goes(0), .clock_runs_on = true, .ends_with_song = shot},
                                          {.event = picture_shakes, .before = turn_goes(0)},
                                          {.before = turn_comes(3), .then = turn_comes(2)},
                                          {.before = turn_comes(3), .needs = turns_came<3>, .clock_runs_on = true},
                                          {.before = turn_comes(3)},
                                          {.texts = 4}},
                                         begin_level<45>);
    script.beside = knocking;
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next == 3 ? no_turn_there(pictures) : no_turn_moves(pictures); };
    script.turns.came = [](StoryScene& scene, int count) {
        if (count == 5) scene.tools().sound.start(armour);
    };
    return script;
}

StoryScript radar_is_not_broken() {
    StoryScript script = at_headquarters("58", 14, 22,
                           {{.texts = 2, .before = turn_comes(0), .needs = always},
                            {.texts = 3, .before = turn_comes(1), .then = turn_comes(2)},
                            {.before = turn_comes(3), .needs = turns_came<3>},
                            {.texts = 2, .before = turn_comes(4)},
                            {.texts = 2, .before = turn_comes(5)},
                            {.before = turn_comes(6)},
                            {.texts = 2, .before = turn_comes(7)},
                            {.before = turn_goes(7)}},
                           go_to_map<11>);
    return script;
}

}  // namespace

const StoryScript* find_red_ribbon(int scene) {
    static const StoryScript cave = followed_into_cave();
    static const StoryScript escape = cave_falls_in();
    static const StoryScript commander = end_of_commander();
    static const StoryScript radar = radar_is_not_broken();
    return scene == 47 ? &cave : scene == 50 ? &escape : scene == 57 ? &commander : scene == 58 ? &radar : nullptr;
}

}  // namespace game::story
