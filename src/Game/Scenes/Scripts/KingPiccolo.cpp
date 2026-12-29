// King Piccolo: Goku loses the first fight, and drinks the water of the gods.
#include "Game/Scenes/SceneEvents.hpp"
#include "Game/Scenes/LastBlowFigures.hpp"
#include "Game/Scenes/LastBlow.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"

namespace game::story {
namespace {

StoryScript piccolo_scene(const char* pictures, int first_text, int song, std::vector<StoryScript::Part> parts, void (*then)(const ScreenTools&)) {
    return {
        .pictures = pictures,
        .book = 17,
        .first_text = first_text,
        .unused_room = 0x380,
        .song = song,
        .clock_waits_for_opening = false,
        .clock_after_opening = 100,
        .parts = std::move(parts),
        .end = 5000,
        .singles = {.later = 1},
        .turns = {.clear_effects = true},
        .closing = {.then = then},
    };
}

void white_behind(StoryScene& scene) {
    static constexpr engine::Colour white[]{0xffff};
    scene.tools().palettes.load_background(white, 0);
}

StoryScript meets_yajirobe() {
    constexpr int piccolo_lands = 705;
    constexpr int piccolos_song = 24;
    StoryScript script = piccolo_scene("64", 0, 22,
                                       {{.before = turn_comes(1), .needs = single_shown, .clock_runs_on = true},
                                        {.before = turn_comes(1)},
                                        {.before = turn_comes(3), .needs = turns_came<3>},
                                        {.texts = 2, .before = turn_comes(4)},
                                        {.texts = 3, .before = turn_goes(4), .clock_runs_on = true},
                                        {.event = words_in_the_dark, .before = turn_comes(5), .clock_runs_on = true},
                                        {.before = turn_comes(5), .clock_runs_on = true, .fades_music = 1},
                                        {.before = turn_comes(5), .clock_runs_on = true, .ends_with_song = piccolos_song},
                                        {.before = turn_comes(5), .ends_with_song = piccolo_lands},
                                        {.texts = 4, .before = turn_comes(6)},
                                        {.before = turn_comes(7), .then = turn_goes(6)},
                                        {.texts = 3, .before = turn_comes(8)},
                                        {}},
                                       fight<10, 65>);
    script.always = [](StoryScene& scene) {
        if (scene.pictures().in_turn.count() == 6 && scene.pictures().single.count() == 2) white_behind(scene);
    };
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next > 5 ? no_turn_there(pictures) : no_turn_moves(pictures); };
    script.closing.shade = engine::Display::Shade::white;
    return script;
}

StoryScript to_the_water_of_the_gods() {
    constexpr int laughs = 704;
    constexpr int goes_in = 604;
    constexpr int piccolos_song = 24;
    constexpr int next_song = 23;
    StoryScript script = piccolo_scene(
        "65", 20, 22,
        {{.before = turn_comes(1), .needs = single_shown},
         {.texts = 3, .before = goes(0), .clock_runs_on = true},
         {.before = goes(0), .ends_when_complete = true, .clock_runs_on = true},
         {.same_text = true, .before = goes(0), .clock_runs_on = true},
         {.texts = 2, .before = goes(0), .clock_runs_on = true},
         {.before = goes(0), .needs = always, .clock_runs_on = true, .fades_music = 1},
         {.event = piccolo_is_young_again, .before = goes(0), .clock_runs_on = true, .ends_with_song = piccolos_song},
         {.before = comes(2), .then = comes(1) - 20},
         {.before = comes(2), .clock_runs_on = true, .ends_with_song = laughs},
         {.before = comes(2), .clock_runs_on = true},
         {.before = comes(3), .then = turn_comes(2)},
         {.texts = 2, .before = comes(3), .clock_runs_on = true},
         {.before = comes(3), .needs = always},
         {.texts = 3, .before = comes(4), .then = turn_comes(3), .needs = always},
         {.before = turn_comes(4)},
         {.before = turn_comes(5)},
         {.texts = 3, .before = turn_comes(6)},
         {.before = turn_comes(7)},
         {.before = turn_comes(8)},
         {.before = turn_comes(9), .needs = always, .clock_runs_on = true, .fades_music = 1},
         {.before = turn_comes(9), .ends_with_song = next_song},
         {.before = turn_comes(10)},
         {.texts = 2, .before = turn_comes(11)},
         {.before = turn_comes(12)},
         {.before = turn_comes(14), .needs = turns_came<14>, .clock_runs_on = true},
         {.before = turn_comes(14), .clock_runs_on = true},
         {.before = turn_comes(14)},
         {.before = turn_comes(14), .gap = -20, .then = turn_goes(14), .ends_with_song = goes_in},
         {}},
        begin_level<74>);
    script.always = [](StoryScene& scene) {
        const StoryPictures& pictures = scene.pictures();
        if (pictures.in_turn.count() == 3 && pictures.single.count() == 3) white_behind(scene);
        // The original makes it black from here on, although the last picture has not come yet
        constexpr std::size_t first_part_in_dark = 23;
        if (scene.part_number() >= first_part_in_dark) make_backdrop_black(scene);
        // The picture behind these two came last and has spoiled their colours
        constexpr std::size_t second_text_with_them = 25;
        const bool spoiled = pictures.single.all_came() && pictures.in_turn.count() < 15;  // the next one has colours of its own
        if (scene.part_number() == second_text_with_them || spoiled)
            for (const int picture : {12, 13})
                if (picture < pictures.in_turn.count()) pictures.in_turn.load_colours(picture);
    };
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next == 3 ? pictures.single.count() > 4 : no_turn_moves(pictures); };
    return script;
}

StoryScript against_king_piccolo() {
    StoryScript script = piccolo_scene("66", 56, 23,
                         {{.before = turn_comes(1)},
                          {.before = turn_comes(2)},
                          {.before = turn_goes(2), .needs = turns_came<3>, .clock_runs_on = true},
                          {.before = turn_goes(2)},
                          {.needs = always, .sounds = {{.letters = 8, .sound = 912}}},
                          {.sounds = {{.letters = 0, .sound = 218}}}},
                         go_to_map<16>);
    return script;
}

// Nothing of the scene is left in the picture memory for what follows
void clear_screen(const ScreenTools& tools) {
    tools.display.begin_with_sprites(true);
    tools.display.clear();
}

StoryScript before_last_fight() {
    constexpr int piccolos_song = 24;
    constexpr int gong = 205;
    StoryScript script = piccolo_scene("69", 13, piccolos_song,
                                       {{.before = turn_comes(1)}, {.texts = 3, .before = turn_goes(1), .clock_runs_on = true}, {}}, fight<11, 70>);
    script.book = 16;
    // The next scene has the same code and needs it, for figures
    script.unused_room = 0x3b60;
    script.closing = {.shade = engine::Display::Shade::white,
                      .draws_text_twice = true,
                      .clears_effects = true,
                      .ends_with_sound = gong,
                      .stops_music = false,
                      .then = [](const ScreenTools& tools) {
                          clear_screen(tools);
                          fight<11, 70>(tools);
                      }};
    return script;
}

StoryScript the_last_blow() {
    StoryScript script = piccolo_scene("70", 18, 23,
                                       {{.before = turn_comes(1)},
                                        {.before = turn_goes(1), .then = goes(1)},
                                        {.texts = 2, .event = last_blow, .before = turn_comes(2), .then = comes(1)},
                                        {.before = turn_comes(3)},
                                        {.before = turn_goes(3), .clock_runs_on = true},
                                        {.before = turn_goes(3), .stops_music = true},
                                        {.event = piccolo_bursts, .before = turn_comes(4), .clock_runs_on = true},
                                        {.before = turn_comes(4), .needs = always},
                                        {.before = turn_goes(4), .gap = 160, .needs = single_shown, .clock_runs_on = true},
                                        {.before = turn_goes(4), .gap = 160, .clock_runs_on = true},
                                        {.before = turn_goes(4), .gap = 160}},
                                       [](const ScreenTools& tools) {
                                           clear_screen(tools);
                                           tools.stage.go_to(Destination::ending);
                                       });
    script.book = 16;
    script.room_for_figures = BlowFigure::size_of_piccolo + BlowFigure::size_of_explosions;
    script.end = 2000;
    script.box_ends = 400;
    script.backdrop = StoryScript::Backdrop::as_it_comes;
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next == 3 ? no_turn_there(pictures) : no_turn_moves(pictures); };
    script.turns.shares_fade = 4;
    script.closing.speed = engine::Fade::usual_speed / 4;
    script.closing.draws_text_twice = true;
    script.closing.clears_effects = true;
    script.closing.box_sinks = 4;
    return script;
}

}  // namespace

const StoryScript* find_king_piccolo(int scene) {
    static const StoryScript first = meets_yajirobe();
    static const StoryScript second = to_the_water_of_the_gods();
    static const StoryScript third = against_king_piccolo();
    static const StoryScript before_last = before_last_fight();
    static const StoryScript last = the_last_blow();
    return scene == 70 ? &last : scene == 69 ? &before_last : scene == 64 ? &first : scene == 65 ? &second : scene == 66 ? &third : nullptr;
}

}  // namespace game::story
