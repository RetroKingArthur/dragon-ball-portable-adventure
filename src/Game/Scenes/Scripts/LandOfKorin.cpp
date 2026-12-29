// The Land of Korin: Mercenary Tao, the tower and its hermit.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"

#include <map>

namespace game::story {
namespace {

using Shade = engine::Display::Shade;

StoryScript land_of_korin(const char* pictures, int first_text, int song, std::vector<StoryScript::Part> parts, void (*then)(const ScreenTools&)) {
    return {.pictures = pictures,
            .book = 10,
            .first_text = first_text,
            .unused_room = 0x200,
            .song = song,
            .clock_after_opening = 100,
            .parts = std::move(parts),
            .end = 5000,
            .closing = {.then = then}};
}

// Tao arrives, and the first fight with him
StoryScript arrival() {
    StoryScript script = land_of_korin("51", 0, 23,
                                       {{.texts = 4, .before = goes(0), .needs = always, .ends_with_song = 206},
                                        {.pause = 60, .before = turn_comes(0)},
                                        {.before = turn_comes(1)},
                                        {.before = turn_comes(2)},
                                        {}},
                                       fight<4, 52>);
    script.turns.may_come = [](const StoryPictures& pictures, int) { return no_turn_there(pictures); };
    return script;
}

StoryScript after_first_fight() {
    const auto third_picture = [](const StoryPictures& pictures) { return pictures.single.count() == 3 && single_shown(pictures); };
    return land_of_korin("52", 7, 23,
                         {{.texts = 3, .before = turn_goes(0), .fades_music = 1},
                          {.pause = 90, .before = comes(1), .clock_runs_on = true},
                          {.before = comes(1), .needs = always, .ends_when_complete = true},
                          {.same_text = true, .before = turn_comes(1), .needs = always, .ends_with_song = 22},
                          {.before = turn_comes(2)},
                          {.texts = 3, .before = turn_comes(3)},
                          {.texts = 4, .before = turn_comes(4)},
                          {.before = comes(2),
                           .needs = [](const StoryPictures& pictures) { return pictures.in_turn.count() > 4 && turn_shown(pictures); },
                           .button_needs = third_picture,
                           .ends_when_complete = true},
                          {.same_text = true, .before = turn_comes(5), .needs = always, .button_needs = third_picture, .mark_needs = third_picture},
                          {.needs = both_turns_shown},
                          {}},
                         go_on_with<74>);
}

// Up the tower
StoryScript climbing() {
    StoryScript script = land_of_korin("74", 22, 22,
                                       {{.before = goes(0), .needs = single_shown, .clock_runs_on = true},
                                        {.before = comes(1), .needs = always},
                                        {.before = turn_comes(0), .needs = always},
                                        {.texts = 2, .before = turn_comes(1)},
                                        {.before = turn_comes(2)},
                                        {.before = turn_comes(3)},
                                        {.before = turn_comes(4), .needs = turns_came<4>, .clock_runs_on = true},
                                        {.texts = 3, .before = turn_comes(4)},
                                        {}},
                                       [](const ScreenTools& tools) { tools.stage.start_story_small_game(1, 53); });
    script.clock_after_opening = 0;
    script.closing.shade = Shade::white;
    return script;
}

StoryScript after_catching_korin() {
    return land_of_korin("53", 34, 22,
                         {{.before = turn_comes(1)},
                          {.before = turn_comes(2), .clock_runs_on = true},
                          {.before = turn_comes(2), .button_needs = both_turns_shown},
                          {.texts = 2, .before = turn_comes(3), .needs = turns_came<3>, .button_needs = both_turns_shown},
                          {.texts = 4, .before = turn_comes(4), .button_needs = both_turns_shown},
                          {.before = turn_goes(4), .button_needs = both_turns_shown, .ends_after_complete = true},
                          {.same_text = true, .before = turn_comes(5), .needs = always, .button_needs = turn_is_free},
                          {}},
                         go_on_with<54>);
}

StoryScript second_fight() {
    return land_of_korin("54", 45, 23,
                         {{.before = turn_comes(0), .needs = always},
                          {.before = turn_comes(1)},
                          {.before = turn_comes(3), .needs = both_turns_shown, .clock_runs_on = true},
                          {.before = turn_comes(3), .then = turn_goes(3)},
                          {.before = turn_comes(4),
                           .then = comes(1),
                           .needs = both_turns_shown,
                           .button_needs = never,
                           .mark_needs = never,
                           .ends_when = [](const StoryPictures& pictures) { return pictures.in_turn.count() == 4 && no_turn_there(pictures); }},
                          {.same_text = true, .event = red_flashes, .before = turn_comes(4), .ends_with_song = 218},
                          {.texts = 6, .same_text = true}},
                         fight<5, 75>);
}

StoryScript victory() {
    return land_of_korin("75", 55, 22,
                         {{.texts = 2, .before = turn_comes(2)},
                          {.texts = 3, .before = turn_comes(3)},
                          {.texts = 2, .before = turn_comes(4)},
                          {.before = turn_goes(4), .needs = turns_came<5>, .clock_runs_on = true},
                          {.then = turn_goes(4), .needs = always, .ends_after_complete = true, .sounds = {{.letters = 8, .sound = 912, .rings = 80}}},
                          {.same_text = true, .needs = always},
                          {.sounds = {{.letters = 0, .sound = 218}}}},
                         [](const ScreenTools& tools) {
                             constexpr int hand_grenade = 38;
                             go_to_map(tools, 10, hand_grenade, Note::hand_grenade);
                         });
}

StoryScript wish_for_bora() {
    return {
        .pictures = "73",
        .book = 13,
        .first_text = 18,
        .unused_room = 0x380,
        .song = 22,
        .clock_waits_for_opening = false,
        .clock_after_opening = 100,
        .parts = {{.before = comes(1)},
                  {.before = comes(2), .needs = always},
                  {.before = comes(3)},
                  {.before = comes(4), .then = turn_comes(4), .needs = always},
                  {.texts = 2}},
        .end = 3000,
        .read_text_stays = true,
        .backdrop = StoryScript::Backdrop::as_it_comes,
        .always =
            [](StoryScene& scene) {
                constexpr int all_but_last = 4;
                if (scene.pictures().single.count() == all_but_last) make_backdrop_black(scene);
            },
        .turns = {.may_come = [](const StoryPictures&, int) { return true; }},
        .closing = {.stops_music = false, .then = go_to_map<13>},
    };
}

}  // namespace

const StoryScript* find_land_of_korin(int scene) {
    static const std::map<int, StoryScript> scripts{{51, arrival()},      {52, after_first_fight()}, {74, climbing()}, {53, after_catching_korin()},
                                                    {54, second_fight()}, {75, victory()}, {73, wish_for_bora()}};
    const auto found = scripts.find(scene);
    return found == scripts.end() ? nullptr : &found->second;
}

}  // namespace game::story
