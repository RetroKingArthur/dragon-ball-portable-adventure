// How Goku's story begins.
#include "Game/Scenes/Scripts/Scripts.hpp"

namespace game::story {

const StoryScript* find_beginning(int scene) {
    static const StoryScript script{
        .pictures = "beginning",
        .book = 0,
        .song = 26,
        .opening = {{StoryScript::Opening::picture}, {StoryScript::Opening::darkness}, {StoryScript::Opening::box}, {StoryScript::Opening::music}},
        .clock_waits_for_opening = false,
        .parts = {{.texts = 2, .before = comes(0), .needs = always},
                  {.texts = 2, .before = comes(1), .needs = single_shown},
                  {.texts = 2, .before = goes(1), .gap = 120, .needs = single_shown},
                  {.before = comes(2), .needs = always},
                  {.needs = always},
                  {.needs = single_shown}},
        .end = 5000,
        .read_text_stays = true,
        .backdrop = StoryScript::Backdrop::black,
        .closing = {.keeps_effects = true, .clears_effects = true, .then = go_on_with<83>},
        .flicker = {.first_text = 4, .last_text = 6, .picture = 2},
    };
    return scene == 1 ? &script : nullptr;
}

}  // namespace game::story
