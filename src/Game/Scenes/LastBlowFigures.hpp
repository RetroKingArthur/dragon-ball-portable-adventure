#pragma once
// What the last blow of scene 70 shows: Goku, King Piccolo and the explosions on him.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Scenes/StoryScript.hpp"

#include <array>

namespace game {

// Goku rises into the sky until everything is white. The scene's clock stands at 0 before that.
class RisingGoku final : public Screen {
public:
    // `gone` becomes true
    RisingGoku(const ScreenTools& tools, SceneClock& clock, std::uint32_t tiles, std::shared_ptr<bool> gone);

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load, waits, begin_white_sky, white_sky, still_rises, begin_white, into_white };

    void load();
    void go_on();
    void move();
    void draw();

    const ScreenTools& tools_;
    SceneClock& clock_;
    std::shared_ptr<bool> gone_;
    engine::Sprite goku_;
    engine::Fade fade_;
    State state_ = State::load;
    int time_ = 0;
    int x_;  // in 1/256 of a pixel
    int y_;
    int sky_x_ = 0;
    int sky_y_;
};

// What the event tells a figure
struct Cue {
    bool shakes = false;
    bool ends = false;
};

// King Piccolo, who begins to shake; eight explosions on him, again and again; and the last one, which is seen once
class BlowFigure final : public Screen {
public:
    enum class Kind : std::uint8_t { piccolo, explosions, last_explosion };
    static constexpr std::uint32_t size_of_piccolo = 0x7e0;  // of his tiles
    static constexpr std::uint32_t size_of_explosions = 0x3000;

    BlowFigure(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, Kind kind, std::shared_ptr<const Cue> cue);

    bool step(const Input& input) override;

private:
    static constexpr std::size_t most = 8;

    std::size_t count() const { return kind_ == Kind::explosions ? most : 1; }
    void move();
    void shake();
    // False when the last explosion is over
    bool draw();

    const ScreenTools& tools_;
    const SceneClock& clock_;
    Kind kind_;
    std::shared_ptr<const Cue> cue_;
    std::array<engine::Sprite, most> sprites_;
    std::array<std::size_t, most> places_{};  // number of the place where each is now
    std::size_t loaded_ = 0;
    int time_ = 0;
};

}  // namespace game
