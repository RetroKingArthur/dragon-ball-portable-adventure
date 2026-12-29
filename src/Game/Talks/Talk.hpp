#pragma once
// Somebody talks to the player in a level, or the player shows something there: bars come above and below the picture, and the texts appear in a box that slides
// in from above. The buttons do not move him meanwhile.
#include "Game/Talks/TalkActs.hpp"
#include "Game/Talks/TalkScript.hpp"

namespace game {

class Talk final : public Screen {
public:
    static constexpr std::uint32_t tail_size = 0x80;  // of the tiles of the bubble's tail, and then come those of the mark

    // `tiles`: the first free ones for sprites, in bytes from the start of the picture memory
    Talk(Surroundings& around, Player& player, std::shared_ptr<SceneClock> clock, const TalkScript& script, std::uint32_t tiles);

    const TalkScript& script() const { return script_; }
    bool has_texts() const { return !data_.texts.empty(); }

    void begin() override;
    bool step(const Input& input) override;
    // It ends now, by itself or because others end it
    void leave() { acts_->leave(); }

private:
    enum class State : std::uint8_t { start, come, get_ready, box_comes, read, between, close, take_break, come_back, stay };

    void go_to(State state);
    void start();
    void open_bars(TalkBars::Begin how);
    void come();
    void get_ready();
    void open_box();
    void let_box_come();
    void read(const Input& input);
    void wait_for_text();
    void close();
    void come_back();
    bool stay();

    void begin_text();
    void place_box(int y);
    void show_tail();
    void place_mark();
    void draw_text();
    bool is_over() const { return clock_->time() >= data_.end; }
    void end_talking();
    bool is_last_text() const;
    void hold_clock();
    bool other_box() const { return text_ > data_.first_text && data_.text(text_).box != data_.text(text_ - 1).box; }

    static constexpr int text_before_break = 19, text_after_break = 21;

    Surroundings& around_;
    Player& player_;
    std::shared_ptr<SceneClock> clock_;  // the box looks at it even when the talk has gone
    const TalkScript& script_;
    TalkData data_;
    TalkBars bars_;
    std::unique_ptr<TalkActs> acts_;
    engine::Fade fade_;
    State state_ = State::start;
    int step_ = 0;  // since this state began
    int text_;
    int box_y_ = -100;
    Dialog dialog_;
    std::uint32_t letter_tiles_;
    engine::Sprite tail_;
    engine::Sprite mark_;  // asks for the button
    bool had_break_ = false;
};

}  // namespace game
