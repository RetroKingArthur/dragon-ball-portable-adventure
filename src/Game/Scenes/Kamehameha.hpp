#pragma once
// Scene 2: Master Roshi puts out the fire with a Kamehameha. A story before it and one after it, all on one clock.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Scenes/StoryScene.hpp"

namespace game {

// Ka, me, ha, me, HA: each word appears with a picture, and at the last one everything shakes
class Kamehameha {
public:
    // `tiles`: see TextBox
    Kamehameha(const ScreenTools& tools, SceneClock& clock, std::uint32_t tiles);

    // True when the light has swallowed everything, or when the scene has been skipped
    bool step(const Input& input);

private:
    enum class State : std::uint8_t {
        start,
        from_white,
        word_appears,
        light_grows,
        light_fades,
        next_word,
        last_picture,
        shout,
        blast_begins,
        blast,
        begin_white,
        into_white,
        leave,
        leaving
    };

    void start();
    void appear();
    void grow(const Input& input);
    void fade_away(const Input& input);
    void next_word(const Input& input);
    void show_last_picture(const Input& input);
    void shout();
    void begin_blast(const Input& input);
    void blast(const Input& input);
    void begin_white();
    // True when it is all white
    bool go_into_white();
    void leave();

    // True when it is so: then the scene goes dark from here
    bool is_skipped();
    void begin_word();
    void begin_from_dark();
    void go_on_reading(const Input& input);
    void show_picture(bool on);
    void make_backdrop_black();
    void shake();
    void flash();
    void hold_clock();

    const ScreenTools& tools_;
    SceneClock& clock_;
    PictureTrack pictures_;
    TextBox box_;
    engine::Fade fade_;
    std::vector<engine::Colour> flash_colours_;
    State state_ = State::start;
    int word_ = 0;
    int still_dark_ = 0;  // steps before it grows brighter
    int waited_ = 0;
    std::size_t shake_ = 1;
    std::size_t flash_ = 0;
    int flash_time_;
};

class KamehamehaScene final : public Screen {
public:
    static constexpr std::uint32_t unused_room = 0x300;

    KamehamehaScene(const ScreenTools& tools, std::unique_ptr<SceneClock> clock, std::uint32_t tiles);

    void begin() override { before_->begin(); }
    bool step(const Input& input) override;

private:
    // Always false
    bool end();

    enum class Act : std::uint8_t { before, kamehameha, pause, after, end };

    const ScreenTools& tools_;
    std::unique_ptr<SceneClock> clock_;
    std::unique_ptr<StoryScene> before_;  // its text box stays until the end, and later another one comes in front of it
    std::unique_ptr<Kamehameha> kamehameha_;
    std::unique_ptr<StoryScene> after_;
    Act act_ = Act::before;
    int pause_ = 0;
};

}  // namespace game
