#pragma once
// The box in which the stage and the time of a fight are chosen. It only shows what is chosen.
#include "Game/Menus/MenuSprites.hpp"

namespace game {

struct FightRules {
    static constexpr int stages = 6;
    static constexpr int times = 4;
    static constexpr int no_end = 3;

    int stage = 0;
    int time = 1;
    bool is_at_time = false;  // the cursor; otherwise it is at the stage
    bool is_open = false;

    // What the buttons do to them; the box has its sounds from whoever steers it
    void change(int by, bool has_stages);
    int seconds() const;  // as they are kept in the saved game
};

class FightOptions final : public Screen {
public:
    // `picture_palette`: for the picture of the stage; `stages`: they can be chosen. It ends when the rules are not open any more.
    FightOptions(const ScreenTools& tools, const FightRules& rules, bool stages, int picture_palette, std::uint32_t tiles)
        : tools_(tools), rules_(rules), stages_(stages), picture_palette_(picture_palette), sprites_(tools, tiles), layout_(tools.assets, "fight-options") {}

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load_sprites, load_frame, shown };

    void load_sprites();
    void draw();
    void draw_arrows();
    void draw_time();
    void show(engine::Sprite& sprite, int x, int y);  // in the frame

    const ScreenTools& tools_;
    const FightRules& rules_;
    bool stages_;
    int picture_palette_;
    MenuSprites sprites_;
    MenuLayout layout_;
    State state_ = State::load_sprites;
    engine::Sprite cursor_;
    std::array<engine::Sprite, 2> lines_;
    engine::Sprite stage_;
    std::array<engine::Sprite, 4> arrows_;
    std::array<engine::Sprite, 2> digits_;
    std::unique_ptr<Companion> frame_;
};

}  // namespace game
