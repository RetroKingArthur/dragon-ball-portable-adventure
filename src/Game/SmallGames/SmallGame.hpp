#pragma once
// What the two small games have in common: 60 seconds for as much as possible, the result, and the list of the best three. In the story there is no clock:
// the game goes on until enough has been done.
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/SmallGames/Arena.hpp"
#include "Game/SmallGames/Board.hpp"
#include "Game/SmallGames/PaletteGlow.hpp"

#include <functional>
#include <memory>

namespace game {

class SmallGame : public Screen {
public:
    // `next` may be empty: what follows after it
    SmallGame(const ScreenTools& tools, Arena& arena, const engine::Json& table, bool in_story, std::function<void()> next);
    ~SmallGame() override;

    void begin() override;
    bool step(const Input& input) override;

    // For the numbers above
    bool in_story() const { return in_story_; }
    int seconds() const { return seconds_; }
    bool cleared() const { return cleared_; }
    // How much was done, in the story: how much is still to do
    virtual int number() const = 0;
    virtual bool counts_points() const { return false; }
    virtual bool clock_stands() const { return false; }

protected:
    const ScreenTools& tools() const { return tools_; }
    const Board& board() const { return board_; }
    Board& board() { return board_; }
    engine::Sprite& sprite(const char* name, int number = 0) { return board_.sprite(name, number); }
    static bool any_button(const Input& input) { return input.pressed.has(Action::jump) || input.pressed.has(Action::attack); }
    // Of a list on the board that counts up
    static constexpr int count_sound = 101;

    virtual void open_arena() = 0;
    // Each step before anything else
    virtual void move_always() {}
    // Whether the picture can come now
    virtual bool ready() = 0;
    virtual void go() {}
    virtual void play() = 0;
    // The last 20 seconds, in the story: when only a few are missing
    virtual void hurry() = 0;
    virtual bool should_hurry() const = 0;
    virtual bool done() const = 0;
    // Time is up, or everything is done: at once, and in the step after that
    virtual void end_play() {}
    virtual void time_is_up() {}
    virtual void end_story_play() = 0;
    virtual bool has_ended() const { return true; }

    virtual int steps_after_time() const = 0;
    virtual void dim() = 0;
    virtual void open_result() = 0;
    // One step; true when everything has been counted and read
    virtual bool show_result(const Input& input) = 0;
    // The place among the best three, 0: none
    virtual int enter_record() = 0;
    virtual void save_records() = 0;
    virtual void draw_ranking() = 0;
    virtual PaletteGlow::Setting glow() const = 0;

    int time_ = 0;  // in this part of the game

private:
    enum class State : std::uint8_t {
        fade_in, begin_wait, wait, begin_play, play, play_hurried, play_fast, time_up, time_stands, dim, dimming, open_result, show_result,
        enter_record, begin_ranking, begin_glow, show_ranking, leave_ranking, fade_out,
        story, story_hurried, story_fast, clear, cleared, fade_music, story_waits, begin_story_fade, story_fade_out,
    };

    void change_to(State state) {
        state_ = state;
        time_ = 0;
    }
    void start_fast_music();
    // The jingle that says that it is time to hurry is over
    bool jingle_is_over();
    // The clock; true when a second is over
    bool tick();
    void fade_in();
    void fade_music(int steps);
    void draw_ranking_and_title();
    void begin_glow();
    void leave();
    // Each for some of the states. False when the game has ended
    bool step_play(const Input& input);
    bool step_story();
    bool step_ranking(const Input& input);
    void close();

    const ScreenTools& tools_;
    Arena& arena_;
    bool in_story_;
    std::function<void()> next_;
    Board board_;
    State state_ = State::fade_in;
    int seconds_ = 60;
    int steps_played_ = 0;
    int place_ = 0;  // of the new result: 1 to 3
    int player_order_ = 0;
    bool cleared_ = false;
    bool closed_ = false;
    std::unique_ptr<Companion> glow_;
};

}  // namespace game
