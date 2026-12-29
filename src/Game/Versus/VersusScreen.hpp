#pragma once
// Before a fight: the two fighters face each other, with a sign between them.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Versus/Contestant.hpp"

namespace game {

class VersusScreen final : public Screen {
public:
    explicit VersusScreen(const ScreenTools& tools);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load, begin_fade_in, fade_in, open, flash_up, flash_down, wait, begin_fade_out, fade_out, leave };

    void load();
    void open();
    void add_pictures();
    void add_names();
    void flash(int by);
    void place_pictures();
    void leave();

    // Three kinds of stripes that rush to the left behind everything, five of each
    class Stripes {
    public:
        Stripes(const ScreenTools& tools) : tools_(tools) {}
        void load(MenuSprites& sprites, const MenuLayout& layout) { sprites.add_all(looks_, layout, "stripes"); }
        void move();
        void draw();

    private:
        static constexpr std::size_t kinds = 3;
        static constexpr std::size_t count = 5;
        const ScreenTools& tools_;
        std::array<engine::Sprite, kinds> looks_;
        std::array<std::array<int, count>, kinds> x_{};
    };

    // It falls into the picture, and shakes when it has landed
    class Sign {
    public:
        Sign(const ScreenTools& tools) : tools_(tools) {}
        void load(MenuSprites& sprites, const MenuLayout& layout);
        void move();
        void draw();
        bool has_landed() const { return state_ != State::falls; }

    private:
        enum class State : std::uint8_t { falls, shakes, stands };
        const ScreenTools& tools_;
        engine::Sprite look_;
        State state_ = State::falls;
        int scale_ = 0x20000;  // 0x10000 is the normal size
        int time_ = 0;
        int shake_ = 8;
    };

    const ScreenTools& tools_;
    FighterLooks looks_;
    MenuSprites sprites_;
    engine::Fade fade_;
    Stripes stripes_;
    Sign sign_;
    State state_ = State::load;
    std::array<Contestant, 2> contestants_;
    bool names_are_seen_ = false;
    int time_ = 0;
    int top_ = 0;  // what is seen of the picture
    int bottom_ = engine::Display::lines;
    std::array<std::unique_ptr<Companion>, 2> names_;
    std::array<std::unique_ptr<Companion>, 2> pictures_;
};

}  // namespace game
