#pragma once
// Boulders fall down, and smaller stones: how many can be crushed? What they leave behind can stop the clock or be worth points.
#include "Game/SmallGames/Records.hpp"
#include "Game/SmallGames/SmallGame.hpp"

#include <array>

namespace game {

class RockCrushing final : public SmallGame {
public:
    RockCrushing(const ScreenTools& tools, RockArena& arena, bool in_story, std::function<void()> next);

    int number() const override;
    bool counts_points() const override { return true; }
    bool clock_stands() const override { return clock_stands_; }

    // What happens in the level
    void add_points(int points) { points_ += points; }
    void add_boulder() { ++boulders_.count; }
    void add_stone() { ++stones_.count; }
    // For so many steps
    void stop_clock(int steps);

private:
    // Crushed ones, and how many of them the result shows so far
    struct Crushed {
        const char* sprites;
        int count = 0;
        int shown = 0;
    };
    enum class Counting : std::uint8_t { wait, begin, count, pause, begin_points, points, begin_read, read, clear, end };
    static constexpr std::size_t slots = 8;

    void open_arena() override { arena_.open(); }
    void move_always() override;
    bool ready() override;
    void play() override;
    void hurry() override { hurries_ = true; }
    bool should_hurry() const override { return left() <= hurry_when_left_; }
    bool done() const override { return left() <= 0; }
    void time_is_up() override;
    void end_story_play() override { arena_.let_nothing_hit_player(); }

    int steps_after_time() const override { return 59; }
    void dim() override;
    void open_result() override;
    bool show_result(const Input& input) override;
    int enter_record() override;
    void save_records() override;
    void draw_ranking() override;
    PaletteGlow::Setting glow() const override { return {.change = 8, .hold = 10, .rest = 8, .palette = 4, .bright = 13, .normal = 11}; }

    int left() const;  // boulders in the story
    void drop_boulders();
    void drop_stones();
    void count_up(Crushed& what);
    void count_points(const Input& input);
    void show_counts();
    void draw_result();

    RockArena& arena_;
    int hurry_when_left_;
    std::array<int, 2> steps_between_stones_{};  // usually, and in a hurry
    bool hurries_ = false;
    int steps_ = 0;
    bool clock_stands_ = false;
    int clock_stands_for_ = 0;

    struct Boulder {
        RockArena::Thing thing = RockArena::nothing;
        int column = 0;
    };
    std::array<Boulder, slots> falling_{};
    int steps_since_boulder_ = 0;

    int points_ = 0;  // ten times what the lists show
    Crushed boulders_{"boulders"};
    Crushed stones_{"stones"};
    Counting counting_ = Counting::wait;
    Crushed* counted_ = &boulders_;
    bool counts_fast_ = false;
    int points_shown_ = 0;
    Best best_{};
};

}  // namespace game
