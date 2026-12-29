// The two tournaments: before them, before and after each fight, and at their end.
#include "Game/Scenes/Scripts/Scripts.hpp"

#include <map>

namespace game::story {
namespace {

using enum StoryScript::Opening;
using Parts = std::vector<StoryScript::Part>;

constexpr int first = 7;  // books of the tournaments
constexpr int second = 14;

template <int scene>
void go_on_in_scene(const ScreenTools& tools) {
    tools.stage.go_on_in_scene(scene);
}

// Around a tournament

bool turn_is_free_for(const StoryPictures& pictures, int) { return turn_is_free(pictures); }

StoryScript around_tournament(const char* pictures, int book, int first_text, Parts parts, void (*then)(const ScreenTools&)) {
    return {
        .pictures = pictures,
        .book = book,
        .first_text = first_text,
        .unused_room = 0x200,
        .song = 22,
        .opening = {{low_box}, {picture}, {picture_in_turn, darkness, music}},
        .clock_waits_for_opening = false,
        .arrival = {.speed = 0x1000},
        .parts = std::move(parts),
        .end = 9000,
        .backdrop = StoryScript::Backdrop::black,
        .singles = {.later = 1, .hold_up_others = false},
        .turns = {.may_come = turn_is_free_for, .clear_effects = true, .clear_kept_effects = true},
        .closing = {.draws_read_text = true, .clears_effects = true, .then = then},
    };
}

StoryScript before_first() {
    return around_tournament("5", first, 0,
                             {{.before = comes(1), .needs = always, .clock_runs_on = true},
                              {.before = turn_comes(0), .then = comes(1), .needs = always},
                              {.before = turn_comes(1), .needs = newest_turn_there},
                              {.before = turn_comes(2), .needs = newest_turn_there},
                              {.before = turn_comes(3), .needs = always},
                              {.before = turn_comes(4), .needs = newest_turn_there, .clock_runs_on = true},
                              {.before = turn_comes(4), .needs = always},
                              {.before = turn_comes(5), .then = turn_comes(5) - 30, .needs = newest_turn_there},
                              {.before = turn_comes(5), .gap = 2, .needs = always},
                              {.needs = newest_turn_there},
                              {.needs = always}},
                             go_on_in_scene<21>);
}

StoryScript after_first() {
    StoryScript script = around_tournament("12", first, 33,
                                           {{.before = comes(0), .gap = 30, .needs = always, .clock_runs_on = true},
                                            {.before = comes(0), .gap = 30, .then = turn_comes(1), .needs = always},
                                            {.before = turn_comes(1)},
                                            {.before = turn_comes(2)},
                                            {.before = turn_goes(2), .clock_runs_on = true},
                                            {.before = turn_goes(2), .sounds = {{.letters = 11, .sound = 912}, {.letters = 11, .sound = 218}}, .clock_runs_on = true},
                                            {.before = turn_comes(3), .gap = 40, .needs = always},
                                            {.before = turn_goes(3)}},
                                           [](const ScreenTools& tools) {
                                               constexpr int jackies_wig = 36;
                                               go_to_map(tools, 7, jackies_wig, Note::jackies_wig);
                                           });
    script.box_speed = StoryScript::at_once;
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next % 2 == 1 ? no_turn_there(pictures) : turn_is_free(pictures); };
    script.closing.speed = engine::Fade::usual_speed / 4;
    return script;
}

StoryScript before_second() {
    StoryScript script = around_tournament("13", second, 0,
                                           {{.before = goes(0), .needs = always, .clock_runs_on = true},
                                            {.before = goes(0), .then = comes(1), .needs = always},
                                            {.before = turn_comes(1)},
                                            {.before = turn_comes(2)},
                                            {.before = turn_goes(2), .clock_runs_on = true},
                                            {.before = turn_goes(2), .then = turn_comes(3)},
                                            {.before = turn_goes(3), .needs = both_turns_shown, .clock_runs_on = true},
                                            {.before = turn_goes(3), .then = turn_comes(5)},
                                            {.texts = 2}},
                                           go_on_in_scene<24>);
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next <= 2 ? no_turn_there(pictures) : turn_is_free(pictures); };
    return script;
}

StoryScript krillin_is_dead() {
    constexpr int scream = 922;
    constexpr int piccolos_song = 24;
    constexpr int laughs = 704;
    StoryScript script = around_tournament("20", second, 32,
                                           {{.before = comes(0), .needs = always, .clock_runs_on = true},
                                            {.before = comes(0), .then = comes(1), .needs = always},
                                            {.before = turn_comes(1)},
                                            {.before = turn_comes(2)},
                                            {.before = turn_comes(3), .needs = both_turns_shown, .clock_runs_on = true},
                                            {.before = turn_comes(3)},
                                            {.before = turn_goes(3), .gap = 40, .needs = both_turns_shown},
                                            {.before = turn_goes(4), .then = goes(0), .stops_music = true},
                                            {.before = comes(1), .waits = 90, .sound_after_wait = scream, .needs = always, .ends_with_song = piccolos_song},
                                            {.before = comes(2), .needs = always, .ends_with_song = laughs},
                                            {.before = comes(3), .needs = always},
                                            {.before = comes(4)},
                                            {.texts = 2, .before = comes(5), .needs = always},
                                            {.before = turn_comes(7)},
                                            {.sounds = {{.letters = 14, .sound = 218}}}},
                                           [](const ScreenTools& tools) {
                                               constexpr int level = 14;
                                               constexpr int shens_hat = 39;
                                               constexpr int next_scene = 62;
                                               if (wins(tools, level, shens_hat))
                                                   tools.stage.show_note_and_scene(Note::shens_hat, next_scene);
                                               else
                                                   tools.stage.show_note_and_map(Note::saving);
                                           });
    script.box_speed = StoryScript::at_once;
    script.turns.may_come = [](const StoryPictures& pictures, int next) {
        const int singles = pictures.single.count();
        // The original asks a long gone picture whether it is still there, and it is another by now. That is good: both are mixed, and only one can be at a time.
        constexpr int last = 7;
        if (next == last) return no_turn_there(pictures);
        return turn_is_free(pictures) && (next != 5 || singles > 3) && (next != 6 || singles > 5);
    };
    return script;
}

// Around a fight

StoryScript around_fight(const char* pictures, int book, int first_text, engine::Display::Shade comes_from, Parts parts, void (*then)(const ScreenTools&)) {
    return {
        .pictures = pictures,
        .book = book,
        .first_text = first_text,
        .unused_room = 0x480,
        .song = 23,
        .opening = {{low_box, picture}, {picture_in_turn, darkness, music, box_arrives}},
        .clock_waits_for_opening = false,
        .box_slides_in = false,
        .arrival = {.shade = comes_from, .begins_at_once = true},
        .parts = std::move(parts),
        .end = 3000,
        .backdrop = StoryScript::Backdrop::black,
        .pictures_bring_backdrop = true,
        .singles = {.later = 1, .hold_up_others = false},
        .turns = {.may_come = [](const StoryPictures&, int) { return true; }, .clear_effects = true, .clear_kept_effects = true},
        .closing = {.draws_read_text = true, .stops_music = false, .then = then},
    };
}

template <int number, int next_scene>
void tournament_fight(const ScreenTools& tools) {
    constexpr int gong = 701;
    fight<number, next_scene>(tools);
    tools.sound.start(gong);
}

StoryScript before_fight(const char* pictures, int book, int first_text, Parts parts, void (*then)(const ScreenTools&)) {
    StoryScript script = around_fight(pictures, book, first_text, engine::Display::Shade::black, std::move(parts), then);
    script.closing.shade = engine::Display::Shade::white;
    return script;
}

bool first_two_come_alone(const StoryPictures& pictures, int next) { return next > 1 || no_turn_there(pictures); }

StoryScript after_fight(const char* pictures, int book, int text, void (*then)(const ScreenTools&)) {
    return around_fight(pictures, book, text, engine::Display::Shade::white, {{}}, then);
}

StoryScript before_fight_1() {
    StoryScript script = before_fight("6", first, 12,
                                      {{.before = turn_goes(0)},
                                       {.before = turn_goes(1)},
                                       {.before = turn_comes(3), .then = turn_goes(1)},
                                       {.before = turn_comes(3)},
                                       {.before = turn_comes(4), .clock_runs_on = true},
                                       {.before = turn_comes(4)},
                                       {}},
                                      tournament_fight<1, 7>);
    script.song = 22;
    script.turns.may_come = first_two_come_alone;
    return script;
}

StoryScript before_fight_2() {
    StoryScript script = before_fight("8", first, 21,
                                      {{.before = turn_goes(0)},
                                       {.before = turn_comes(2)},
                                       {.before = turn_goes(1), .then = turn_comes(3)},
                                       {.before = turn_goes(3)},
                                       {}},
                                      tournament_fight<2, 9>);
    script.turns.may_come = first_two_come_alone;
    return script;
}

// The other one comes, says something, and both stand there
Parts usual_parts(int last_texts) {
    return {{.before = turn_comes(1)}, {.before = turn_goes(1), .clock_runs_on = true}, {.before = turn_goes(1), .then = turn_comes(2)}, {.texts = last_texts}};
}

StoryScript first_is_won() {
    StoryScript script = after_fight("7", first, 19, go_on_with<22>);
    script.song = 22;
    return script;
}

StoryScript lost_or_won() {
    StoryScript script = after_fight("19", second, 29, go_on_with<20>);
    script.parts = {{.before = turn_goes(0)}, {.texts = 2}};
    script.turns.may_come = [](const StoryPictures& pictures, int next) { return next != 1 || no_turn_there(pictures); };
    return script;
}

}  // namespace

const StoryScript* find_tournament(int scene) {
    static const std::map<int, StoryScript> scripts{
        {5, before_first()},
        {6, before_fight_1()},
        {7, first_is_won()},
        {8, before_fight_2()},
        {9, after_fight("9", first, 26, go_on_with<23>)},
        {10, before_fight("10", first, 28, usual_parts(1), tournament_fight<3, 11>)},
        {11, after_fight("11", first, 32, go_on_with<12>)},
        {12, after_first()},
        {13, before_second()},
        {14, before_fight("14", second, 11, usual_parts(2), tournament_fight<7, 15>)},
        {15, after_fight("15", second, 16, go_on_with<25>)},
        {16, before_fight("16", second, 18, {{.before = turn_comes(1)}, {.before = turn_goes(1)}, {.texts = 2}}, tournament_fight<8, 17>)},
        {17, after_fight("17", second, 22, go_on_with<26>)},
        {18, before_fight("18", second, 24, usual_parts(2), tournament_fight<9, 19>)},
        {19, lost_or_won()},
        {20, krillin_is_dead()},
    };
    const auto found = scripts.find(scene);
    return found == scripts.end() ? nullptr : &found->second;
}

}  // namespace game::story
