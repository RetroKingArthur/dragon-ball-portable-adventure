#pragma once
// A scene that tells a part of the story: pictures above, texts to read below, and music. It plays a StoryScript.
#include "Game/Scenes/StoryScript.hpp"
#include "Game/Scenes/TextBox.hpp"

namespace game {

class StoryScene final : public Screen {
public:
    // `tiles`: see TextBox
    StoryScene(const ScreenTools& tools, std::unique_ptr<SceneClock> clock, const StoryScript& script, std::uint32_t tiles);

    void begin() override;
    bool step(const Input& input) override;

    // Only the text box stays
    void take_pictures_away();

    // For the events
    const ScreenTools& tools() const { return tools_; }
    const StoryScript& script() const { return script_; }
    TextBox& box() { return box_; }
    const SceneClock& clock() const { return *clock_; }
    SceneClock& clock() { return *clock_; }
    const StoryPictures& pictures() const { return pictures_; }
    // Where the tiles of figures may lie, see StoryScript::room_for_figures
    std::uint32_t figure_tiles() const { return figure_tiles_; }
    // It stays until it ends or the scene does
    const Companion& show_figure(std::unique_ptr<Screen> figure) { return *figures_.emplace_back(tools_.stage.open(std::move(figure))); }
    void show_next_single() { show_next(pictures_.single); }
    // False when it has no place yet
    bool show_next_in_turn();
    void take_single_away() { pictures_.single.clear(); }
    // In which part of the script the scene is; it stays there when the scene is skipped
    std::size_t part_number() const { return part_; }
    bool skipped() const { return clock_->skipped(); }
    // The clock does not pass the moment that this part of the script waits for
    void hold_clock();
    void end_part();
    void start_event(std::unique_ptr<SceneEvent> event) { event_ = std::move(event); }
    // The text that is there has been read; the next one begins when it is wanted
    void end_text();
    void begin_text();

private:
    enum class State : std::uint8_t { opening, fade_in, read, fade_out, fading_out, end };
    using Part = StoryScript::Part;

    void open();
    void open(StoryScript::Opening now);
    void arrive();
    void go_by_time();
    void read(const Input& input);
    // False when the scene is somewhere else now, and this step is over
    bool read_text(Input input);
    void run_event(const Input& input);
    void go_beside(const Input& input);
    void play_letter_sounds();
    bool text_may_go_on() const;
    bool ends_by_itself() const;
    // False when a picture that is due holds up all others
    bool next_pictures();
    // False when a picture is due but has no room yet
    bool next_single();
    void next_in_turn();
    void hold_text_back();
    bool text_is_held_back();
    bool turn_has_place() const;
    bool is_over() const;
    void begin_closing();
    engine::Display::Shade closing_shade() const;
    void draw_closing_text();
    void show_next(PictureTrack& track);
    void flicker();

    bool all_read() const { return part_ == script_.parts.size(); }
    // After the last one: one in which nothing is special
    const Part& part() const {
        static const Part over;
        return all_read() ? over : script_.parts[part_];
    }
    bool part_reads_until_end() const { return !all_read() && part().reads_until_end; }
    bool is(StoryScript::Condition condition) const { return condition == nullptr || condition(pictures_); }

    const ScreenTools& tools_;
    std::unique_ptr<SceneClock> clock_;
    const StoryScript& script_;
    StoryPictures pictures_;
    std::uint32_t figure_tiles_;
    std::vector<std::unique_ptr<Companion>> figures_;
    TextBox box_;
    engine::Fade fade_;
    State state_ = State::opening;
    std::size_t opened_ = 0;
    std::size_t part_ = 0;
    int texts_of_part_ = 0;  // that have been read
    int waited_ = 0;
    int closing_waited_ = 0;
    int text_ = 0;
    bool text_begun_ = false;
    bool text_held_back_ = false;  // until its picture comes
    int still_ = 0;                // steps in which no picture has moved meanwhile
    std::unique_ptr<SceneEvent> event_;
    std::unique_ptr<SceneEvent> beside_;
    int timer_ = 0;
    int arrival_time_ = 0;
    int pause_ = 0;
    int rings_ = 0;  // steps that a sound still lasts
    int ringing_text_ = 0;
    std::vector<engine::Colour> flicker_colours_[2];
    int flicker_time_ = 0;
};

}  // namespace game
