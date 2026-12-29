#pragma once
// Figures that move in front of the pictures of a scene. `tiles` is their place in the picture memory.
#include "Game/Scenes/SceneClock.hpp"
#include "Game/Screens/Stage.hpp"

#include <array>
#include <functional>

namespace game {

class StoryScene;

// The cloud: it comes from the right, too fast, turns back a little, waits in the air, and flies on.
class FlyingNimbus final : public Screen {
public:
    // `leaves`: time of the scene's clock; `there` becomes true when it waits
    FlyingNimbus(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int leaves, std::shared_ptr<bool> there);

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load, ready, comes, turns_back, waits, leaves, goes, gone };

    void move();
    void draw();

    const ScreenTools& tools_;
    const SceneClock& clock_;
    int leaves_;
    std::shared_ptr<bool> there_;
    engine::Sprite cloud_;
    State state_ = State::load;
    int x_;  // in 1/256 of a pixel
    int y_;
    int angle_ = 0;
};

// What Oolong wished for: it falls from the sky and stays where it lands.
class FallingWish final : public Screen {
public:
    // `ends`: time of the scene's clock; `landed` becomes true
    FallingWish(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int ends, std::shared_ptr<bool> landed);

    bool step(const Input& input) override;

private:
    const ScreenTools& tools_;
    const SceneClock& clock_;
    int ends_;
    std::shared_ptr<bool> landed_;
    engine::Sprite wish_;
    int steps_ = 0;
    bool lies_ = false;
};

// Two groups of clouds, four in each: they stand or rise, again and again, while the scene wants it.
class Clouds final : public Screen {
public:
    static constexpr std::uint32_t size = 0xe00;  // of their tiles
    static constexpr std::size_t groups = 2;
    static constexpr std::size_t clouds = 4;
    enum class Kind : std::uint8_t { gas_left, gas_right, smoke };  // Pilaf's gas on both sides of the picture; what hides Oolong when he changes
    enum class Now : std::uint8_t { not_yet, there, over };

    Clouds(const ScreenTools& tools, std::uint32_t tiles, Kind kind, std::function<Now()> now);

    void begin() override;
    bool step(const Input& input) override;

private:
    struct Group {
        engine::Sprite cloud;
        std::array<int, clouds> x{};
        std::array<int, clouds> y{};  // in 1/256 of a pixel
    };
    void rise();
    void draw(Group& group);

    const ScreenTools& tools_;
    Kind kind_;
    std::function<Now()> now_;
    std::array<Group, groups> groups_;
    int time_ = 0;
    int sound_time_ = 0;
    int ended_ = 0;  // animations that came to their end
};

// Clouds that are there in some parts of a scene's script
void show_clouds(StoryScene& scene, std::uint32_t tiles, Clouds::Kind kind, std::size_t first_part, std::size_t last_part);

// The ring above somebody who has died. It moves with the background that shows him.
class Halo final : public Screen {
public:
    static constexpr std::uint32_t size = 0xb00;  // of its tiles
    static constexpr int palette = 2;

    enum class Side : std::uint8_t { left, right };  // where he stands: on the second or on the third background

    // `ends`: time of the scene's clock
    Halo(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int ends, Side side = Side::right);

    bool step(const Input& input) override;

private:
    void follow();

    const ScreenTools& tools_;
    const SceneClock& clock_;
    int ends_;
    Side side_;
    engine::Sprite ring_;
    int steps_ = 0;
};

// Eight stones that fall down in front of the picture, again and again, each after a while of its own
class FallingStones final : public Screen {
public:
    static constexpr std::uint32_t size = 0x3080;  // more than their tiles need

    // `ends`: time of the scene's clock
    FallingStones(const ScreenTools& tools, const SceneClock& clock, std::uint32_t tiles, int ends);

    bool step(const Input& input) override;

private:
    static constexpr std::size_t stones = 8;
    enum class State : std::uint8_t { falls, waits, starts };
    struct Stone {
        engine::Sprite sprite;
        State state = State::falls;
        int x = 0;
        int y = 0;
        int speed = 0;
        int wait = 0;
    };
    void move();
    void draw();

    const ScreenTools& tools_;
    const SceneClock& clock_;
    int ends_;
    std::array<Stone, stones> stones_;
    std::size_t loaded_ = 0;
};

}  // namespace game
