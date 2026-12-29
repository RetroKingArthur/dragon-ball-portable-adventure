// Between the fights at the very end: a lesson before the first one, before a fight that was lost begins again, and before each of the others.
#include "Game/Scenes/Scripts/Scripts.hpp"

#include <map>

namespace game::story {
namespace {

constexpr int scene_after_lessons = 40;

// A fight, and the scene that comes when it is won
struct LessonFight {
    std::uint8_t number;  // in the saved game: which one begins again after it was lost
    std::int16_t fight;
    int next_scene;
};
constexpr LessonFight first_fight{0, 0, 87};
constexpr LessonFight second_fight{2, 41, 88};
constexpr LessonFight third_fight{3, 42, 89};
constexpr LessonFight fourth_fight{4, 43, scene_after_lessons};

template <const LessonFight& next>
void lesson_fight(const ScreenTools& tools) {
    tools.saves.now().lesson_fight = next.number;
    fight<next.fight, next.next_scene>(tools);
}

// After a lost fight: its lesson again
void repeat_lesson(const ScreenTools& tools) {
    switch (tools.saves.now().lesson_fight) {
    case first_fight.number: return tools.stage.start_scene(85);
    case second_fight.number: return tools.stage.start_scene(87);
    case third_fight.number: return tools.stage.start_scene(88);
    case fourth_fight.number: return tools.stage.start_scene(89);
    default: return tools.stage.end_all();
    }
}

StoryScript make_lesson(int first_text, int texts, const StoryScript::Part& first, void (*then)(const ScreenTools&)) {
    using enum StoryScript::Opening;
    return {
        .pictures = "lessons",
        .book = 19,
        .first_text = first_text,
        .unused_room = 0x180,
        .song = 22,
        .opening = {{darkness}, {picture}, {picture_in_turn}, {box}, {music}},
        .parts = {first, {.texts = texts - 1}},
        .end = 3000,
        .read_text_stays = true,
        .backdrop = StoryScript::Backdrop::black,
        .turns = {.may_come = [](const StoryPictures&, int) { return true; }, .clear_effects = true},
        .closing = {.shade = engine::Display::Shade::white, .then = then},
    };
}

}  // namespace

const StoryScript* find_lesson(int scene) {
    static const StoryScript::Part before_pictures{.before = comes(0), .jumps_to_gap = true, .needs = always};
    static const StoryScript::Part with_picture{.before = turn_comes(0), .gap = 0, .jumps_to_gap = true, .then = comes(0)};
    static const std::map<int, StoryScript> scripts{
        {85, make_lesson(0, 7, before_pictures, lesson_fight<first_fight>)},
        {86, make_lesson(7, 2, with_picture, repeat_lesson)},
        {87, make_lesson(9, 4, before_pictures, lesson_fight<second_fight>)},
        {88, make_lesson(13, 9, before_pictures, lesson_fight<third_fight>)},
        {89, make_lesson(22, 7, before_pictures, lesson_fight<fourth_fight>)},
    };
    const auto found = scripts.find(scene);
    return found == scripts.end() ? nullptr : &found->second;
}

}  // namespace game::story
