#pragma once
// A note on black: something can be used from now on, or the game is being saved. After any other note the one about saving follows.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Scenes/SceneClock.hpp"
#include "Game/Scenes/TextBox.hpp"
#include "Game/Screens/Stage.hpp"

#include <functional>

namespace game {

class NoteScreen final : public Screen {
public:
    // `caller` may be empty; `then` too: it is what follows when the game has been saved. Instead of `note` another one comes first if it is due.
    NoteScreen(const ScreenTools& tools, Note note, std::shared_ptr<NoteCaller> caller, std::function<void()> then);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, arrive, read, begin_fade_out, fade_out, end };

    // For the box: it goes when the time is over
    class Clock final : public SceneClock {
    public:
        int time() const override { return time_; }
        void set_time(int time) override { time_ = time; }
        bool skipped() const override { return false; }

    private:
        int time_ = 0;
    };

    void arrive();
    // True when it has been read
    bool read(Input input);
    void save_game();
    void end();

    const ScreenTools& tools_;
    std::shared_ptr<NoteCaller> caller_;
    std::function<void()> then_;
    int text_;  // the number of the note, or `saved`
    Clock clock_;
    TextBox box_;
    engine::Fade fade_;
    State state_ = State::start;
    bool begun_ = false;
    int text_stays_ = 0;  // steps before the button works
};

}  // namespace game
