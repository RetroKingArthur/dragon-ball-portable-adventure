#pragma once
// What makes one talk inside a level different from the others. Where its boxes are and how long the pauses last is in the data, see TalkData.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Levels/Camera.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace game {

struct TalkScript {
    static constexpr int none = -1;
    // The time of a talk can be over while the box still comes, when somebody took very long to get to his place
    enum class Late : std::uint8_t { ends, ends_with_cue, talks };
    // Between two texts the sprites can disappear behind the bars, and come back with the next one
    enum class SpritesBetween : std::uint8_t { stay, go_at_once, go_with_box };

    int number = 0;  // of the scene
    int level = none;
    bool opens_level = true;  // otherwise it goes on in the one that runs, and only the bars come
    int book = none;
    int song = none;
    engine::Display::InBars in_bars = engine::Display::InBars::box;  // at the beginning
    SpritesBetween sprites_between = SpritesBetween::stay;
    bool shows_box_at_once = false;  // otherwise when its picture is there
    Late late = Late::ends;
    bool hides_sprites_at_end = false;
    int begins_after = 0;  // steps, when everybody is at his place
    // Those who take part wait for these: with which texts, after the last one, and when the bars have gone
    std::vector<int> cues;
    bool cue_after_talk = false;
    bool cue_at_end = false;
    bool forgets_cue = false;  // a little later
    bool gives_camera = true;  // it goes back to the player slowly
    int next_scene = none;     // then the level ends
    bool saves = false;        // before it
    std::uint32_t unused_room = 0;  // for sprites, in bytes
    bool removes_status = false;
};

const TalkScript& talk_script(int number);
bool has_talk(int number);

struct TalkData {
    struct Box {
        Point place;
        int tail = 0;  // of the bubble, where the speaker is
        bool mirrored = false;
        bool from_above = false;
    };
    struct Text {
        int box = 0;
        int waits = 0;  // steps before it
    };
    int first_text = 0;
    std::vector<Box> boxes;
    std::vector<Text> texts;
    int end = 0;  // time of the clock after the last text
    std::optional<Point> after_skip;  // where the player stands then, in pixels

    TalkData(const engine::Assets& assets, int talk);

    int last_text() const { return first_text + static_cast<int>(texts.size()) - 1; }
    const Text& text(int number) const { return texts.at(static_cast<std::size_t>(number - first_text)); }
    const Box& box_of(int number) const { return boxes.at(static_cast<std::size_t>(text(number).box)); }
};

std::vector<engine::Colour> talk_colours(const engine::Assets& assets);
std::vector<int> falling_pieces(const engine::Assets& assets);  // in the talk with Blue, beside the player

}  // namespace game
