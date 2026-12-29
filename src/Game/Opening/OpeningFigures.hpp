#pragma once
// What moves in the opening while its pictures change.
#include "Game/Opening/Opening.hpp"

#include <array>

namespace game {

// The cloud flies from the right to the left over the name, and takes it away behind itself
class PassingNimbus final : public Screen {
public:
    // `background`: of the name
    PassingNimbus(const ScreenTools& tools, const engine::Sprite& cloud, const engine::Sprite& trail, int background, std::shared_ptr<const OpeningClock> clock);

    void begin() override { cut_off_at(255); }
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { waits, flies, only_trail };

    // The name is seen on the left of this place
    void cut_off_at(int x);
    void fly();
    void show_trail(int x);

    const ScreenTools& tools_;
    engine::Sprite cloud_;
    engine::Sprite trail_;
    int background_;
    std::shared_ptr<const OpeningClock> clock_;
    State state_ = State::waits;
    int x_;  // in 1/64 of a pixel
};

// A picture that comes in from the side, slower and slower
class SlidingPicture final : public Screen {
public:
    SlidingPicture(engine::Display& display, int background, int from, int to, int steps);

    void begin() override { show(); }
    bool step(const Input& input) override;

private:
    void show() const { display_.scroll_x(background_, x_ >> 16); }

    engine::Display& display_;
    int background_;
    int steps_left_;
    int x_;  // in 1/65536 of a pixel
    int speed_;
    int slower_;
};

// The seven Dragon Balls: they come together, wait, turn faster and faster, and fly apart
class BallCircle final : public Screen {
public:
    static constexpr std::size_t balls = 7;
    using Balls = std::array<engine::Sprite, balls>;

    // `bursts` becomes true when they fly apart
    BallCircle(const ScreenTools& tools, const Balls& sprites, std::shared_ptr<OpeningClock> clock, std::shared_ptr<bool> bursts);

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, begin_to_come, come, wait, begin_to_turn, turn, burst, fly_apart };

    void move();
    void show();

    const ScreenTools& tools_;
    Balls balls_;
    std::shared_ptr<OpeningClock> clock_;
    std::shared_ptr<bool> bursts_;
    State state_ = State::start;
    // All in 1/65536
    int angle_ = 0;
    int turning_ = 0;
    int turning_grows_ = 0;
    int radius_ = 0;
    int widening_ = 0;
    int widening_grows_ = 0;
};

// After a button: everything becomes white, as soon as no other fade is in the way
class GoWhite final : public Screen {
public:
    GoWhite(engine::Display& display, std::shared_ptr<Opening::Skipping> skipping) : display_(display), skipping_(std::move(skipping)) {}

    bool step(const Input& input) override;

private:
    engine::Display& display_;
    std::shared_ptr<Opening::Skipping> skipping_;
    int time_ = 0;
};

}  // namespace game
