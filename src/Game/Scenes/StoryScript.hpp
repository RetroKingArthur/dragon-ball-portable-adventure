#pragma once
// How a scene of the story goes, as data: what is read, when the pictures wait for the reader, and where the scene goes on afterwards.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Scenes/PictureTrack.hpp"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace game {

class StoryScene;

// The pictures of a scene: one after the other on the first background, in front of them others that take turns on two backgrounds
struct StoryPictures {
    PictureTrack single;
    PictureTrack in_turn;
    // A figure in front of them has arrived. The figure itself sets it.
    std::shared_ptr<bool> figure_there = std::make_shared<bool>(false);
};

// Something that happens in a scene besides reading. It lasts until `step` returns false.
class SceneEvent {
public:
    SceneEvent() = default;
    SceneEvent(const SceneEvent&) = delete;
    SceneEvent& operator=(const SceneEvent&) = delete;
    virtual ~SceneEvent() = default;
    // In the step that ends the part before it
    virtual void begin(StoryScene&) {}
    virtual bool step(StoryScene& scene, const Input& input) = 0;
    virtual bool can_be_skipped() const { return true; }
};
using MakeSceneEvent = std::unique_ptr<SceneEvent> (*)();

// A time of the scene's clock. Most belong to a picture: they are in the converted data with the pictures.
struct Moment {
    enum class Of : std::uint8_t { clock, single_comes, single_goes, turn_comes, turn_goes };
    Of of = Of::clock;
    int number = 0;  // of the picture, or the time
    int later = 0;

    constexpr Moment operator+(int steps) const { return {of, number, later + steps}; }
    constexpr Moment operator-(int steps) const { return {of, number, later - steps}; }
    int time(const StoryPictures& pictures) const;
};

struct StoryScript {
    using Condition = bool (*)(const StoryPictures& pictures);

    // `only_sprites`: of all layers, and the first background; the others are off until something shows them.
    // `darkness`: the picture will come out of the colour of `arrival`; `low_box`: a box that is below the screen at once, until `box_arrives`
    enum class Opening : std::uint8_t { only_sprites, picture, picture_in_turn, darkness, box, low_box, box_arrives, music };

    // A sound while a text comes
    struct LetterSound {
        int letters = 0;  // it starts when so many are there, and again in each step until the next letter
        int sound = 0;
        int rings = 0;  // steps that the scene does not end before
    };

    // One or more texts, or an event between them
    struct Part {
        int texts = 1;
        bool same_text = false;           // it goes on with the last text of the part before
        MakeSceneEvent event = nullptr;   // instead of a text
        int pause = 0;                    // instead of a text: nothing happens for so many steps

        // While this part lasts, the clock waits `gap` steps before this moment. Without it: before the end of the scene
        std::optional<Moment> before = {};
        int gap = 60;
        bool jumps_to_gap = false;         // the clock goes there at once
        std::optional<Moment> then = {};   // when it is over the clock jumps to this moment; if none is named, to `before`

        int waits = 0;             // steps before the text begins to go on
        int sound_after_wait = 0;
        Condition needs = nullptr;         // for the text to go on; usually a picture in turn, and none of them moves
        Condition button_needs = nullptr;  // else the button does nothing yet
        Condition mark_needs = nullptr;    // else nothing asks for the button, and it only makes its sound
        Condition shows_mark = nullptr;    // else nothing asks for the button, but it works
        Condition ends_when = nullptr;     // it ends without a button
        bool reads_until_end = false;      // in the step in which `ends_when` is true the text still goes on
        bool ends_when_complete = false;   // the same, when all letters are there
        bool ends_after_complete = false;  // the same, one step later
        // With the same clock, which goes on from part to part
        int lasts = 0;          // after so many steps the next part begins, with the same text
        int pressed_every = 0;  // the player's button does nothing; the scene presses it, each time after so many steps
        // The same, without a sound: in each step in which this is true
        Condition pressed_when = nullptr;
        std::vector<LetterSound> sounds = {};

        bool clock_runs_on = false;        // when it is over: no jump
        int ends_with_song = 0;
        bool stops_music = false;
        int fades_music = 0;  // so many steps for each sixteenth of the loudness
    };

    std::string pictures;  // name of the converted data
    int book = 0;
    int first_text = 0;
    // In the picture memory, before the tiles of the text box, in bytes: what nobody uses, and the tiles of figures
    std::uint32_t unused_room = 0;
    std::uint32_t room_for_figures = 0;
    int song = 0;

    // What happens in each step
    std::vector<std::vector<Opening>> opening = {{Opening::picture}, {Opening::picture_in_turn}, {Opening::darkness}, {Opening::box}, {Opening::music}};
    bool clock_waits_for_opening = true;
    std::optional<int> clock_after_opening = {};

    bool pictures_come_while_opening = false;  // those in turn
    bool box_slides_in = true;
    int box_speed = 4;
    static constexpr int at_once = 100;
    struct Arrival {
        engine::Display::Shade shade = engine::Display::Shade::black;
        int speed = engine::Fade::usual_speed;
        int waits = 0;  // steps before it begins; the clock stands at 0
        bool begins_at_once = false;  // the darkness is there before the first step
        bool holds_clock = false;  // at 0, until it is over
        bool skip_ends_scene = false;  // Start leads out of the scene without another fade
    } arrival = {};
    bool goes_on = false;        // from another part of the same scene: the mark of the text box is there already
    bool clears_screen = false;  // what was there before the scene goes away at once
    void (*prepare)(StoryScene& scene) = nullptr;  // before the first step

    std::vector<Part> parts;
    int end = 0;  // of the clock
    std::optional<int> box_ends = {};  // when it stays longer than this part of a scene
    // The text that was read stays until the next one begins; otherwise it is gone one step before
    bool holds_clock_after_text = false;  // in each step, and not in the one in which it is read
    bool read_text_stays = false;
    // The colour behind everything, in each step of the reading
    enum class Backdrop : std::uint8_t { black_after_singles, black, as_it_comes };
    Backdrop backdrop = Backdrop::black_after_singles;
    bool pictures_bring_backdrop = false;  // a new picture brings this colour too, otherwise it makes it black

    Condition hides_text = nullptr;  // it is read, but not seen

    // Sounds that belong to the clock and not to a text
    struct TimedSound {
        Moment moment;
        int sound = 0;
    };
    std::vector<TimedSound> sounds = {};
    // In each step of the reading
    void (*always)(StoryScene& scene) = nullptr;

    // Goes on beside the reading and the events as long as it wants
    MakeSceneEvent beside = nullptr;

    struct Singles {
        int later = 0;  // steps after its time that a picture comes
        bool hold_up_others = true;  // one that has no room yet lets the pictures in turn wait too
    } singles = {};
    struct Turns {
        int later = 0;  // as for the single ones
        // Whether the next picture may come; usually when none moves
        bool (*may_come)(const StoryPictures& pictures, int next) = nullptr;
        bool restart_text = true;  // the text that is there begins anew when one comes
        bool clear_effects = false;  // before a new one, unless it keeps them
        bool clear_kept_effects = false;
        void (*came)(StoryScene& scene, int count) = nullptr;  // so many
        // This picture comes out of the dark together with the single one. The original ends the fade for it, and both are there at once
        std::optional<std::size_t> shares_fade = {};
    } turns = {};

    struct Closing {
        engine::Display::Shade shade = engine::Display::Shade::black;
        int speed = engine::Fade::usual_speed;
        std::optional<engine::Display::Shade> shade_when_skipped = {};
        bool skip_hides_text = false;  // only in the step in which Start is pressed
        bool draws_text_twice = false;  // in the step in which it begins
        bool draws_read_text = false;   // the last one, in the step in which it has been read
        bool keeps_effects = false;  // see engine::Fade
        bool clears_effects = false;
        int ends_with_sound = 0;
        // The box goes down by so many lines in each step, and nothing fades. When all is read this waits for the last single picture to go. The text is not seen
        // in it when the scene was skipped.
        int box_sinks = 0;
        bool stops_music = true;
        int fades_music = 1;  // see Part
        // When the scene is skipped during this text, so many steps pass before it begins
        struct SkipWaits {
            int text = -1;
            int steps = 0;
        } skip_waits = {};
        bool waits_for_pictures = false;  // until none moves
        Condition shows_text = nullptr;   // of the last text; one that was skipped is then shown as while it was read
        void (*then)(const ScreenTools& tools) = nullptr;
    } closing = {};

    // While these texts (counted from 0) are read, the picture flickers between two sets of colours
    struct Flicker {
        static constexpr int never = -1;
        int first_text = never;
        int last_text = never;
        int picture = 0;
    } flicker = {};
};

// For the scripts
namespace story {

constexpr Moment at(int time) { return {Moment::Of::clock, time}; }
// A picture on the first background, and one of those that take turns
constexpr Moment comes(int picture) { return {Moment::Of::single_comes, picture}; }
constexpr Moment goes(int picture) { return {Moment::Of::single_goes, picture}; }
constexpr Moment turn_comes(int picture) { return {Moment::Of::turn_comes, picture}; }
constexpr Moment turn_goes(int picture) { return {Moment::Of::turn_goes, picture}; }

inline bool always(const StoryPictures&) { return true; }
inline bool never(const StoryPictures&) { return false; }
inline bool figure_there(const StoryPictures& pictures) { return *pictures.figure_there; }
inline bool single_shown(const StoryPictures& pictures) { return pictures.single.status() == PictureTrack::Status::shown; }
inline bool turn_shown(const StoryPictures& pictures) { return pictures.in_turn.status() == PictureTrack::Status::shown; }
// It has slid to its place, whatever the other does
inline bool newest_turn_there(const StoryPictures& pictures) { return pictures.in_turn.newest_at_place(); }
inline bool both_turns_shown(const StoryPictures& pictures) { return pictures.in_turn.shown() == 2; }
inline bool turn_is_free(const StoryPictures& pictures) { return pictures.in_turn.there() < 2; }
inline bool no_turn_moves(const StoryPictures& pictures) { return pictures.in_turn.status() != PictureTrack::Status::moving; }
inline bool no_turn_there(const StoryPictures& pictures) { return pictures.in_turn.status() == PictureTrack::Status::gone; }
template <int count>
bool turns_came(const StoryPictures& pictures) {
    return pictures.in_turn.count() >= count;
}

}  // namespace story
}  // namespace game
