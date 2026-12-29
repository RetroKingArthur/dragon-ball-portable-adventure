#pragma once
// What a small game shows at the upper edge, the clock and how much was done, and the words in the middle: READY, GO and so on.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/SmallGames/Arena.hpp"
#include "Game/SmallGames/SmallGame.hpp"
#include "Game/Status/Signs.hpp"

#include <array>
#include <vector>

namespace game {

class NumberDisplay final : public Screen {
public:
    NumberDisplay(const ScreenTools& tools, Arena& arena, const SmallGame& game) : tools_(tools), arena_(arena), game_(game), signs_(tools) {}
    ~NumberDisplay() override;

    void begin() override;
    bool step(const Input& input) override;

    Signs& signs() { return signs_; }
    // After somebody else has used the background
    void draw_again();

private:
    static constexpr int large_count = 5;
    static constexpr int small_count = 8;

    // Points are small numbers at the right, everything else are large ones at the left
    bool is_small() const { return game_.counts_points() && !game_.in_story(); }
    // The large digits of the rocks move when they are drawn, those of Korin whenever they are set, the hidden ones too
    bool moves_seen_only() const { return game_.counts_points(); }
    void add(engine::Sprite& sprite, int tiles, engine::Sprite look);
    // Before the game begins the digits come in one after the other
    void count_in();
    void come_in();
    void set_numbers();
    void draw();
    void draw_time();
    void draw_large();
    void draw_small();

    const ScreenTools& tools_;
    Arena& arena_;
    const SmallGame& game_;
    Signs signs_;
    engine::Sprite clock_;
    std::array<engine::Sprite, 2> seconds_;
    std::array<engine::Sprite, large_count> large_;
    std::vector<std::uint32_t> places_;
    std::array<int, small_count> above_{};  // how far each digit still has to come down
    int clock_y_ = -32;
    int time_ = 0;
    bool counts_in_ = true;
    bool seconds_are_seen_ = false;
    bool said_clear_ = false;
    bool said_time_up_ = false;
};

}  // namespace game
