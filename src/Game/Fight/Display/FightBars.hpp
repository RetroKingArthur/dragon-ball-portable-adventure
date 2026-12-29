#pragma once
// The bars of a fight: health, guard, the clock, and below the energy for waves and great attacks. The second fighter's are mirrored.
#include "Game/Fight/Display/FightEffects.hpp"

#include <array>
#include <memory>

namespace game {

class FightBars final : public Screen {
public:
    struct Setup {
        int seconds = 0;  // without_end: a sign for that is shown; less than that: no clock
        bool second_is_unknown = false;  // his name is "???"
    };
    static constexpr int without_end = -1;

    FightBars(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightEffects& effects, Setup setup);

    void begin() override;
    bool step(const Input& input) override;

    void slide_in();
    // Neither do they slide in, nor does a sign say that the time is over
    bool ready() const { return !busy_; }
    void start_clock() { state_ = State::counts; }
    void stop_clock() { state_ = State::shown; }
    int seconds() const { return seconds_; }
    void say_time_is_over();
    // The energy for a great attack is there
    void flash(int side);

private:
    friend class BarSlide;
    friend class TimeOverSign;
    friend class StandingBars;
    enum class State : std::uint8_t { idle, slides, shown, counts };
    // Pieces that stay as they are when they have come in
    enum Piece : std::uint8_t { frame, other_frame, clock, face, other_face, name, other_name, badge, energy_start, energy_end, other_badge, other_energy_end, other_energy_start, pieces };
    static constexpr int health_slide = pieces + 1;
    static constexpr int energy_slide = pieces;
    static constexpr int slides = pieces + 2;
    struct Slide {
        int x = 0;  // still to go, and how far in one step
        int y = 0;
        int step_x = 0;
        int step_y = 0;
        bool done = false;
    };

    void set_up_pieces();
    void set_up_cells();
    // The first picture of a sprite whose tiles stay
    void prepare(engine::Sprite& sprite) const;
    void step_slide(int number);
    void slide_piece(int number);
    void fill_health();
    void count_down();
    void show_all();
    void show_health(int lower);
    void show_health_of(int side, int y);
    void show_guard_of(int side, int y);
    void show_energy_of(int side, int y);
    void show_time();
    void show_digit(int variant, std::uint32_t place, int x);
    void show_cell(engine::Sprite& cell, int side, int number, int y);

    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    FightEffects& effects_;
    Setup setup_;
    State state_ = State::idle;
    std::array<engine::Sprite, pieces> pieces_;
    std::array<engine::Sprite, 9> health_cells_;
    std::array<engine::Sprite, 9> guard_cells_;
    std::array<engine::Sprite, 16> charge_cells_;
    std::array<engine::Sprite, 9> energy_cells_;
    std::array<Slide, slides> slides_;
    std::vector<std::unique_ptr<Companion>> slide_companions_;
    std::array<int, 2> shown_health_{};  // follows the real one slowly
    int seconds_;
    int until_next_second_ = 960;  // in 1/16 steps
    int steps_ = 0;
    bool busy_ = false;
    int sign_left_ = 0;
};

// Each piece that slides in has its own turn, in the order of the original
class BarSlide final : public Screen {
public:
    BarSlide(FightBars& bars, int number) : bars_(bars), number_(number) {}
    bool step(const Input&) override {
        bars_.step_slide(number_);
        return true;
    }
    int number() const { return number_; }

private:
    FightBars& bars_;
    int number_;
};

// What does not change is put on the list of sprites once
class StandingBars final : public Screen {
public:
    StandingBars(const ScreenTools& tools, const FightSight& sight, FightBars& bars) : tools_(tools), sight_(sight), bars_(bars) {}
    bool step(const Input& input) override;

private:
    const ScreenTools& tools_;
    const FightSight& sight_;
    FightBars& bars_;
    engine::SpriteList::Kept kept_;
    bool is_kept_ = false;
};

class TimeOverSign final : public Screen {
public:
    TimeOverSign(const ScreenTools& tools, FightEffects& effects, FightBars& bars) : tools_(tools), effects_(effects), bars_(bars) {}
    bool step(const Input& input) override;

private:
    const ScreenTools& tools_;
    FightEffects& effects_;
    FightBars& bars_;
};

class EnergyFlash final : public Screen {
public:
    EnergyFlash(const ScreenTools& tools, int side);
    bool step(const Input& input) override;
    int side() const { return side_; }

private:
    const ScreenTools& tools_;
    int side_;
    int steps_ = 0;
    std::array<engine::Colour, 16> own_{};
};

}  // namespace game
