// Master Roshi puts out the fire on the mountain of the Ox King.
#include "Game/Scenes/Kamehameha.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"

namespace game::story {
namespace {

StoryScript roshi_invites_goku() {
    using enum StoryScript::Opening;
    constexpr int end = 6000;
    // Two steps before the next picture everything waits
    const auto until = [](int picture) { return StoryScript::Part{.before = turn_comes(picture), .gap = 2, .needs = always, .clock_runs_on = true}; };
    const auto until_it_comes = [](int picture) { return StoryScript::Part{.before = turn_comes(picture), .gap = 2, .then = turn_comes(picture) + 1, .needs = always}; };
    return {
        .pictures = "3",
        .book = 4,
        .first_text = 22,
        .unused_room = 0x300,
        .song = 22,
        .opening = {{only_sprites, box, picture, picture_in_turn, darkness, music}},
        .clock_waits_for_opening = false,
        .box_slides_in = false,
        .parts = {until(1),
                  until_it_comes(1),
                  until(1),
                  until(1),
                  {.before = turn_comes(2), .then = turn_comes(2) + 1, .needs = always},
                  until(3),
                  until_it_comes(3),
                  until(4),
                  until(4),
                  until_it_comes(4),
                  until_it_comes(5),
                  {.gap = 2, .jumps_to_gap = true, .needs = always, .clock_runs_on = true},
                  {.same_text = true, .gap = 0, .jumps_to_gap = true, .needs = always}},
        .end = end,
        .holds_clock_after_text = true,
        .read_text_stays = true,
        .backdrop = StoryScript::Backdrop::as_it_comes,
        // It waits until the other is gone, see scene 20
        .turns = {.may_come = [](const StoryPictures& pictures, int next) { return next < 4 || no_turn_there(pictures); }, .restart_text = false},
        .closing = {.then = go_to_map<4>},
    };
}

constexpr int box_ends = 6000;  // in scene 2
constexpr auto comes_if_it_can = [](const StoryPictures& pictures, int) { return pictures.in_turn.has_room(); };

StoryScript roshi_arrives() {
    using enum StoryScript::Opening;
    return {
        .pictures = "2-before",
        .book = 4,
        .unused_room = KamehamehaScene::unused_room,
        .song = 22,
        .opening = {{darkness}, {picture}, {picture_in_turn}, {box}, {music}},
        .clock_waits_for_opening = false,
        .box_slides_in = false,
        .parts = {{.before = turn_comes(0), .gap = 2, .then = turn_comes(0) - 4, .needs = always, .shows_mark = never, .pressed_when = [](const StoryPictures& pictures) { return pictures.in_turn.is_time(-2); }},
                  {.before = turn_comes(1), .gap = 2, .then = turn_comes(1) - 4, .needs = always},
                  {.before = turn_comes(2), .gap = 20, .needs = always, .clock_runs_on = true},
                  {.before = turn_comes(1), .needs = always, .clock_runs_on = true},
                  {.before = turn_comes(2), .then = turn_goes(1) - 2, .needs = always},
                  {.before = turn_goes(2), .needs = always}},
        .end = 900,
        .box_ends = box_ends,
        .holds_clock_after_text = true,
        .read_text_stays = true,
        .backdrop = StoryScript::Backdrop::as_it_comes,
        .singles = {.hold_up_others = false},
        .turns = {.may_come = [](const StoryPictures& pictures, int next) { return next != 2 || no_turn_moves(pictures); }, .restart_text = false},
        .closing = {.shade = engine::Display::Shade::white,
                    .shade_when_skipped = engine::Display::Shade::black,
                    .skip_hides_text = true,
                    .stops_music = false,
                    .fades_music = 0,
                    .then = [](const ScreenTools&) {}},
    };
}

StoryScript roshi_explains() {
    using enum StoryScript::Opening;
    constexpr int end = 1880;
    constexpr int last_pictures = end - 2;
    return {
        .pictures = "2-after",
        .book = 4,
        .first_text = 11,
        .unused_room = KamehamehaScene::unused_room,
        .opening = {{darkness, box}, {picture}, {picture_in_turn}, {}},
        .clock_waits_for_opening = false,
        .box_slides_in = false,
        .arrival = {.shade = engine::Display::Shade::white, .speed = engine::Fade::usual_speed / 2},
        .goes_on = true,
        .parts = {{.before = comes(0), .gap = 2, .then = turn_comes(0) + 1, .needs = always},
                  {.before = turn_goes(0) - 10, .gap = 2, .needs = always},
                  {.before = turn_comes(2), .gap = 2, .then = turn_comes(2) + 1, .needs = always},
                  {.before = at(last_pictures), .gap = 0, .needs = always, .clock_runs_on = true},
                  {.before = at(last_pictures), .gap = 0, .jumps_to_gap = true, .needs = always, .clock_runs_on = true},
                  {.before = at(last_pictures), .gap = 0, .jumps_to_gap = true, .needs = always, .clock_runs_on = true},
                  {.same_text = true, .gap = 0, .jumps_to_gap = true, .needs = always}},
        .end = end,
        .box_ends = box_ends,
        .holds_clock_after_text = true,
        .read_text_stays = true,
        .backdrop = StoryScript::Backdrop::as_it_comes,
        .singles = {.hold_up_others = false},
        .turns = {.later = 1, .may_come = comes_if_it_can, .restart_text = false},
        // As slow as the one before it
        .closing = {.stops_music = false, .fades_music = 0, .then = [](const ScreenTools&) {}},
    };
}

}  // namespace

const StoryScript& before_kamehameha() {
    static const StoryScript before = roshi_arrives();
    return before;
}

const StoryScript& after_kamehameha() {
    static const StoryScript after = roshi_explains();
    return after;
}

const StoryScript* find_fire_mountain(int scene) {
    static const StoryScript after = roshi_invites_goku();
    return scene == 3 ? &after : nullptr;
}

}  // namespace game::story
