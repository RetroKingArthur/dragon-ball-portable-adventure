#include "Game/Scenes/Scripts/Scripts.hpp"

#include "Game/Scenes/StoryScene.hpp"

namespace game::story {

const StoryScript* find_script(int scene) {
    static constexpr const StoryScript* (*parts_of_story[])(int){
        find_beginning, find_kame_house, find_fire_mountain, find_oolong, find_pilaf, find_roshis_school, find_jingle_village, find_baba,
        find_red_ribbon, find_tournament, find_king_piccolo, find_land_of_korin, find_lesson};
    for (const auto find : parts_of_story)
        if (const StoryScript* script = find(scene); script != nullptr) return script;
    return nullptr;
}

StoryScript usual_scene(const char* pictures, int book, int first_text, std::vector<StoryScript::Part> parts, void (*then)(const ScreenTools&)) {
    using enum StoryScript::Opening;
    return {.pictures = pictures,
            .book = book,
            .first_text = first_text,
            .unused_room = 0x380,
            .song = 22,
            .opening = {{low_box}, {picture}, {picture_in_turn, darkness, music}},
            .clock_waits_for_opening = false,
            .clock_after_opening = 100,
            .box_slides_in = false,
            .arrival = {.skip_ends_scene = true},
            .clears_screen = true,
            .parts = std::move(parts),
            .end = 3000,
            .singles = {.hold_up_others = false},
            .turns = {.may_come = [](const StoryPictures& pictures, int) { return turn_is_free(pictures); }, .clear_effects = true},
            .closing = {.draws_text_twice = true, .then = then}};
}

void make_backdrop_black(StoryScene& scene) {
    static constexpr engine::Colour black[]{0};
    scene.tools().palettes.load_background(black, 0);
}

void go_to_map(const ScreenTools& tools, int level) {
    tools.saves.now().level = static_cast<std::uint8_t>(level);
    tools.stage.show_note_and_map(Note::saving);
}

bool wins(const ScreenTools& tools, int level, int thing) {
    Save& save = tools.saves.now();
    save.level = static_cast<std::uint8_t>(level);
    return !Unlocks::has(save.unlocks.found, thing);
}

void go_to_map(const ScreenTools& tools, int level, int thing, Note note) { tools.stage.show_note_and_map(wins(tools, level, thing) ? note : Note::saving); }

}  // namespace game::story
