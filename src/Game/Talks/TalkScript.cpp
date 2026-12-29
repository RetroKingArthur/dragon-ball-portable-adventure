#include "Game/Talks/TalkScript.hpp"

#include "Engine/Renderer/Colours/Palettes.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>

namespace game {
namespace {

using enum engine::Display::InBars;
using Between = TalkScript::SpritesBetween;

const std::array scripts{
    TalkScript{.number = 4, .level = 7, .book = 3, .song = 0x17, .late = TalkScript::Late::ends_with_cue, .begins_after = 80, .cue_after_talk = true, .unused_room = 0x6800},
    TalkScript{.number = 27, .level = 2, .book = 1, .song = 0x17, .in_bars = box_and_sprites, .late = TalkScript::Late::talks, .cues = {1, 7}, .cue_after_talk = true, .unused_room = 0x6000},
    TalkScript{.number = 30, .level = 59, .book = 2, .song = 13, .begins_after = 200, .cues = {11}, .cue_at_end = true, .forgets_cue = true, .unused_room = 0x6800},
    TalkScript{.number = 34, .level = 14, .book = 5, .song = 0x17, .in_bars = box_and_sprites, .cues = {9, 16, 17}, .cue_at_end = true, .unused_room = 0x6800},
    TalkScript{.number = 43, .opens_level = false, .in_bars = nothing, .begins_after = TalkScript::none, .cue_at_end = true, .gives_camera = false, .unused_room = 0x6f00},
    TalkScript{.number = 44, .level = 0x1f, .book = 8, .song = 0x17, .in_bars = box_and_sprites, .begins_after = 80, .cues = {23}, .cue_after_talk = true, .cue_at_end = true, .unused_room = 0x6800},
    TalkScript{.number = 45, .level = 0x1f, .opens_level = false, .book = 8, .song = 0x17, .begins_after = 80, .cue_after_talk = true, .next_scene = 46, .unused_room = 0x6f00, .removes_status = true},
    TalkScript{.number = 49, .level = 0x25, .book = 9, .song = 0x17, .begins_after = 80, .cues = {11}, .cue_at_end = true, .unused_room = 0x6800},
    TalkScript{.number = 55, .level = 0x3c, .book = 11, .in_bars = box_and_sprites, .gives_camera = false, .unused_room = 0x6000},
    TalkScript{.number = 56, .level = 42, .begins_after = 0x1b7, .gives_camera = false, .unused_room = 0x6000},
    TalkScript{.number = 62, .level = 0x3d, .book = 15, .song = 0x18, .in_bars = box_and_sprites, .cues = {2}, .cue_at_end = true, .forgets_cue = true, .unused_room = 0x6800},
    TalkScript{.number = 63, .level = 0x3d, .opens_level = false, .book = 15, .song = 0x18, .sprites_between = Between::go_at_once, .shows_box_at_once = true, .hides_sprites_at_end = true, .begins_after = 80, .cues = {14},
               .cue_after_talk = true, .next_scene = 64, .saves = true, .unused_room = 0x6f00, .removes_status = true},
    TalkScript{.number = 67, .level = 0x35, .book = 16, .song = 0x18, .sprites_between = Between::go_with_box, .begins_after = 60, .cues = {2, 6, 12}, .cue_after_talk = true, .unused_room = 0x6c80},
    TalkScript{.number = 79, .level = 0x47, .book = 6, .song = 0x16, .in_bars = box_and_sprites, .shows_box_at_once = true, .begins_after = 0x70, .cues = {16, 17}, .cue_after_talk = true, .gives_camera = false,
               .unused_room = 0x6800},
    TalkScript{.number = 80, .level = 0x18, .book = 6, .song = 0x17, .in_bars = box_and_sprites, .begins_after = 180, .cue_at_end = true, .unused_room = 0x6800},
    TalkScript{.number = 81, .level = 60, .opens_level = false, .book = 11, .sprites_between = Between::go_at_once, .shows_box_at_once = true, .hides_sprites_at_end = true, .begins_after = 80, .cue_after_talk = true,
               .next_scene = 56, .unused_room = 0x6f00, .removes_status = true},
    TalkScript{.number = 82, .level = 0x34, .book = 13, .song = 0x17, .begins_after = 0x7c, .cues = {1, 9, 17}, .cue_after_talk = true, .unused_room = 0x70c0},
    TalkScript{.number = 83, .level = 0, .begins_after = 119, .gives_camera = false, .unused_room = 0x6800},
    TalkScript{.number = 84, .level = 8, .book = 4, .song = 0x16, .begins_after = 80, .next_scene = 3, .unused_room = 0x6800},
};

Point point(const engine::Json& pair) { return {pair.list().at(0).whole(), pair.list().at(1).whole()}; }

}  // namespace

bool has_talk(int number) { return std::ranges::find(scripts, number, &TalkScript::number) != scripts.end(); }

const TalkScript& talk_script(int number) {
    const auto* const found = std::ranges::find(scripts, number, &TalkScript::number);
    if (found == scripts.end()) throw std::runtime_error("there is no talk " + std::to_string(number));
    return *found;
}

TalkData::TalkData(const engine::Assets& assets, int talk) {
    const engine::Json table = assets.table("talks");
    const engine::Json& own = table["talks"][std::to_string(talk)];
    if (const engine::Json* const place = own.find("after_skip")) after_skip = point(*place);
    if (own.find("texts") == nullptr) return;
    first_text = own["first_text"].whole();
    end = own["end"].whole();
    for (const engine::Json& box : own["boxes"].list())
        boxes.push_back({.place = point(box["place"]), .tail = box["tail"].whole(), .mirrored = box["mirrored"].yes(), .from_above = box["from_above"].yes()});
    for (const engine::Json& text : own["texts"].list()) texts.push_back({.box = text["box"].whole(), .waits = text["waits"].whole()});
}

std::vector<engine::Colour> talk_colours(const engine::Assets& assets) {
    const engine::Json table = assets.table("talks");
    return engine::read_colours(table["colours"]);
}

std::vector<int> falling_pieces(const engine::Assets& assets) {
    const engine::Json table = assets.table("talks");
    std::vector<int> places;
    for (const engine::Json& place : table["falling_pieces"].list()) places.push_back(place.whole());
    return places;
}

}  // namespace game
