#pragma once
// What the player and others do while a talk runs: one small class for each talk.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Scenes/SceneClock.hpp"
#include "Game/Talks/TalkBars.hpp"

#include <memory>

namespace game {

class TalkActs {
public:
    // `around`, `player`: of the level. `clock`: of the scene
    struct Stage {
        Surroundings& around;
        Player& player;
        SceneClock& clock;
        TalkBars& bars;
    };
    explicit TalkActs(const Stage& stage) : stage_(stage) {}
    TalkActs(const TalkActs&) = delete;
    TalkActs& operator=(const TalkActs&) = delete;
    virtual ~TalkActs() = default;

    virtual void prepare() {}  // before the level opens
    virtual void begin() {}
    virtual void begin_picture() {}  // everything is set up
    // `step` counts from 0 in each of these. While the picture gets brighter or the bars come
    virtual void come(int step);
    virtual void has_come() {}
    // True when everybody is at his place
    virtual bool get_ready(int) { return true; }
    virtual void begin_talking() {}
    virtual void box_is_there(int /*text*/) {}
    // While the box waits for the next text
    virtual void between(int /*text*/, int /*step*/) {}
    virtual void end_talking() {}
    // True when it is over, and the bars have gone
    virtual bool close(int step) { return close_usually(step); }
    // Only in one talk: the player does something, and the talk goes on after it
    virtual bool has_break() const { return false; }
    virtual bool take_break() { return true; }
    virtual bool shows_tail() { return true; }
    // The camera and more go back to the level
    virtual void hand_over();
    // The talk goes, whether it was skipped or not. What was changed in the level is as usual again
    virtual void leave() {}

protected:
    enum Pose : std::int16_t { stands = 0, watches = 79 };

    Surroundings& around() { return stage_.around; }
    Player& player() { return stage_.player; }
    PlayerState& me() { return stage_.player.it(); }
    SceneClock& clock() { return stage_.clock; }
    TalkBars& bars() { return stage_.bars; }

    void press(std::uint16_t keys) { around().press(keys); }
    void cue() { ++around().level().cue; }
    // Presses the button until he is there; false as long as he is on his way
    bool walk_right(int beyond);
    bool walk_left(int beyond);
    // He watches the others, and looks like this
    void pose(int look, bool repeats = true);
    void look(int look, bool repeats);
    // In 1/256 pixels. False if it was there already
    bool move_camera_x(int by, int limit);
    bool move_camera_y(int by, int limit);
    // The same, but it stops at `goal`, in pixels
    void glide_camera_x(int by, int goal) { glide(camera_.x, around().camera_shift().x, by, goal); }
    void glide_camera_y(int by, int goal) { glide(camera_.y, around().camera_shift().y, by, goal); }
    // One line in each step, and at least so long until all is over
    bool close_usually(int step, int lasts = 64);
    // The picture goes dark or white behind the bars
    void begin_shade(engine::Display::Shade shade, int speed);
    bool shade() { return fade_.step(); }
    engine::Fade& fade() { return fade_; }

    Body::Pair camera_{0, 0};  // how far it has been shifted, in 1/256 pixels

private:
    static void glide(int& parts, int& shift, int by, int goal);

    Stage stage_;
    engine::Fade fade_{stage_.around.tools().display};
};

std::unique_ptr<TalkActs> make_talk_acts(int talk, const TalkActs::Stage& stage);

}  // namespace game
