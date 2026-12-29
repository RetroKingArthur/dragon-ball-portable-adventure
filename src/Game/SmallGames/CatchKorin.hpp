#pragma once
// Korin runs, hops and vanishes on his tower: how often can he be caught?
#include "Game/SmallGames/Records.hpp"
#include "Game/SmallGames/SmallGame.hpp"


namespace game {

class CatchKorin final : public SmallGame {
public:
    CatchKorin(const ScreenTools& tools, KorinArena& arena, bool in_story, std::function<void()> next);

    void begin() override;
    int number() const override { return caught_; }

private:
    void open_arena() override;
    void move_always() override;
    bool ready() override { return !arena_.loading(); }
    void go() override;
    void play() override;
    void hurry() override { arena_.make_korin_stronger(); }
    bool should_hurry() const override;
    bool done() const override { return caught_now_ && caught_ <= 0; }
    void end_play() override { arena_.stop_korin(); }
    void end_story_play() override { arena_.stop_korin(); }
    bool has_ended() const override { return arena_.korin_has_stopped(); }

    int steps_after_time() const override { return 120; }
    void dim() override;
    void open_result() override;
    bool show_result(const Input& input) override;
    int enter_record() override;
    void save_records() override;
    void draw_ranking() override;
    PaletteGlow::Setting glow() const override { return {.change = 15, .hold = 3, .rest = 3, .palette = 4, .bright = 15, .normal = 13}; }

    void count_up(const Input& input);
    void show_count();
    void draw_result();

    enum class Counting : std::uint8_t { wait, begin, count, begin_read, read };

    KorinArena& arena_;
    int caught_ = 0;  // in the story: how often he still has to be caught
    bool caught_now_ = false;
    int camera_x_ = 0;
    int sky_x_ = 0;  // in 1/65536
    Counting counting_ = Counting::wait;
    int counted_ = 0;
    bool counts_fast_ = false;
    Best best_{};
};

}  // namespace game
