#pragma once
// What goes through the whole picture of a level: it shakes, flashes, or everybody stops for a moment.
#include "Game/Screens/Stage.hpp"
#include "Game/Things/Surroundings.hpp"
#include "Game/Things/ThingData.hpp"

namespace game {

// Is there as long as the level
class LevelShake : public Screen {
public:
    explicit LevelShake(Surroundings& around) : around_(around) {}
    ~LevelShake() override;
    bool step(const Input& input) override;

    // 1 to 4: once, 5 to 7: twice as long, 8 to 10: until it is stopped, 0: stops it. A weaker one does not end a stronger one.
    void start(int strength);

private:
    struct Way;
    static const Way& way(int strength);
    void stop();
    void move_level(Body::Pair by);

    Surroundings& around_;
    int strength_ = 0;
    int step_ = 0;
};

// For moments only the sprites, or nothing, is seen
class ScreenFlash final : public Screen {
public:
    ScreenFlash(Surroundings& around, std::vector<FlashStep> steps) : around_(around), steps_(std::move(steps)) {}
    ~ScreenFlash() override;
    void begin() override;
    bool step(const Input& input) override;

private:
    void hide(FlashStep::Seen seen);
    void show_all();

    Surroundings& around_;
    std::vector<FlashStep> steps_;
    std::size_t now_ = 0;
    int time_ = 0;
};

// Only what never stops goes on, or everybody goes at half the speed
class StageStop final : public Screen {
public:
    enum class How : std::uint8_t { stop, slow, stop_then_slow };
    StageStop(Surroundings& around, How how, int steps) : around_(around), how_(how), left_(steps) {}
    ~StageStop() override { around_.level().flags.stop_everybody = false; }
    void begin() override { around_.level().flags.stop_everybody = true; }
    bool step(const Input& input) override;

private:
    Surroundings& around_;
    How how_;
    int left_;
};

}  // namespace game
