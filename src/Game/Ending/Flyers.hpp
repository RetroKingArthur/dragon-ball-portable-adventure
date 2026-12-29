#pragma once
// The two who fly along while the names are read: the hero on his cloud, and further away a plane, or Goku when Krillin is the hero.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"
#include "Game/Screens/Stage.hpp"

#include <array>
#include <memory>

namespace game {

// Comes from the left, falls back and catches up again and again, and leaves to the right when it is time.
class EndingFlyer : public Screen {
public:
    static constexpr std::size_t changes = 8;
    using Pauses = std::array<int, changes>;  // steps between two changes of the speed

    bool step(const Input& input) final;

protected:
    struct Route {
        int x;
        int y;
        int starts_after;
        int speed;  // while it comes; all speeds in 1/65536 of a pixel for each step
        int slower;  // by so much in each step
        int comes_for;
        std::size_t first_change;
        int longer;  // the first pause
        int push;    // when it falls back and catches up
        int rest_spread;  // how much the long pauses differ, a power of two
        int wave_steps;
        int wave_height;
        bool waves_always;
        int waits_before_leaving;
        int leaving;  // how long the way out takes: a larger number is slower
    };

    // `leaves`: becomes true when it is time
    EndingFlyer(const ScreenTools& tools, const Route& route, const Pauses& pauses, std::shared_ptr<const bool> leaves);

    int x() const { return x_ >> 16; }
    int y() const { return y_ >> 16; }
    // Where it was some steps ago
    int height_before(std::size_t steps) const { return trail_.at(steps); }
    void animate(engine::Sprite& sprite) const;  // from its start again when it has ended
    void show(engine::Sprite& sprite, int x, int y) const;
    const ScreenTools& tools() const { return tools_; }

private:
    enum class State : std::uint8_t { start, wait, come, fly, stop, pass, gone };

    void begin_change(std::size_t number);
    void fly();
    void stop();
    void wave();
    void move();
    virtual void passed_middle() {}
    virtual void draw() = 0;

    const ScreenTools& tools_;
    const Route& route_;
    Pauses pauses_;
    std::shared_ptr<const bool> leaves_;
    State state_ = State::start;
    int steps_ = 0;  // in this state
    int x_;          // in 1/65536 of a pixel
    int y_;
    int speed_ = 0;
    int faster_ = 0;  // for each step
    int wave_ = 0;
    std::size_t change_;
    int pause_ = 0;
    bool in_right_half_ = false;
    std::array<int, 20> trail_{};
};

class NimbusRider final : public EndingFlyer {
public:
    struct Sprites {
        engine::Sprite rider;
        engine::Sprite cloud;
        engine::Sprite trail;
    };
    // `surprise`: what he does once before he leaves, and how he looks after it
    struct Surprise {
        engine::AnimationName once;
        engine::AnimationName after;
    };
    NimbusRider(const ScreenTools& tools, const Sprites& sprites, const Surprise& surprise, const Pauses& pauses, std::shared_ptr<const bool> leaves);

private:
    static const Route& way_of_rider();
    void passed_middle() override;
    void draw() override;

    Sprites sprites_;
    Surprise surprise_;
    bool is_surprised_ = false;
};

class FarFlyer final : public EndingFlyer {
public:
    // `trail_x`: where its trail begins, seen from the figure
    FarFlyer(const ScreenTools& tools, const engine::Sprite& figure, const engine::Sprite& trail, int trail_x, const Pauses& pauses,
          std::shared_ptr<const bool> leaves);

private:
    static const Route& way_of_far_flyer();
    void draw() override;

    engine::Sprite figure_;
    engine::Sprite trail_;
    int trail_x_;
};

}  // namespace game
