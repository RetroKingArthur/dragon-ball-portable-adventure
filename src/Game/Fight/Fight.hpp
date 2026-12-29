#pragma once
// The course of a fight of two: they come in, the signs, the fight, the end and the result.
#include "Game/Fight/Display/FightBars.hpp"
#include "Game/Fight/Display/FightBeams.hpp"
#include "Game/Fight/FightSetup.hpp"
#include "Game/Fight/FightPauseMenu.hpp"

#include <functional>
#include <optional>

namespace game {

// What all parts of a fight share
struct FightMoment {
    bool stands_still = false;  // for a moment after a hit
    bool flashes_white = false;  // in this step
    bool flashes_dark = false;   // the same before a great attack
    bool goal_reached = false;   // of the story
    int slowness = 0;            // speeds are halved so many times
    int pause = 0;               // so many steps they still stand still
    int steps = 0;
    bool swings_first = false;  // sounds of blows that take turns
    bool cries_second = false;
    std::array<int, 2> hits{};   // in a row
};

// What the course tells the two fighters and those around them
class FightCast {
public:
    enum class Pose : std::uint8_t { entrance, winner, calm };
    struct Parts {
        FightBars* bars = nullptr;
        FightBeams* beams = nullptr;
        FightEffects* effects = nullptr;
    };
    virtual ~FightCast() = default;
    virtual Parts enter(const FightSetup& setup) = 0;
    virtual void leave() = 0;
    virtual void pose(int side, Pose pose) = 0;
    virtual bool busy(int side) const = 0;  // with a pose, or falling down
    virtual void begin() = 0;
    virtual void win(int side) = 0;
    virtual void lose(int side) = 0;
    virtual void revive(int side) = 0;
    // The next fight of a series follows: he runs away
    virtual void end_series() = 0;
    virtual void stop_hits() = 0;
    virtual void stand_still() = 0;
    virtual void go_on() = 0;
    // Everything else stands still while the player pauses
    virtual void begin_pause() = 0;
    virtual bool pause_is_wanted() const = 0;  // without the button
    virtual void end_pause() = 0;
};

class Fight final : public Screen {
public:
    enum class End : std::uint8_t { won, lost, left };
    // `then`: what follows after the end. A lost fight leads elsewhere if the player can try again.
    Fight(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightMoment& moment, FightCast& cast, FightSetup setup, std::function<void()> then);

    void begin() override;
    bool step(const Input& input) override;
    // The last one of all in each step
    void end_step();

private:
    enum class State : std::uint8_t { fades_in, enters, bars_come, sign, fights, somebody_is_beaten, result, fades_out };
    struct Finish {
        int loser = nobody;
        bool stands_still = true;
        bool slowly = true;
        int sign = 0;
        bool cries = true;
    };
    static constexpr int nobody = -1;

    void enter();
    void begin_step();
    void begin_state();
    bool step_state(const Input& input);
    bool fade(int sixteenths);
    void begin_fighting();
    bool step_fighting(const Input& input);
    bool step_versus();
    bool step_goal();
    bool step_series();
    bool time_is_over() const { return parts_.bars->seconds() == 0; }
    bool is_beaten(int side) const { return sight_.fighter(side).health <= 0; }
    bool finish(const Finish& how);
    void begin_result();
    void begin_series_result();
    void win_versus(int side);
    bool step_beaten();
    bool step_result();
    void show_sign();
    bool wants_pause(const Input& input);
    Input input_in_pause(const Input& input) const;
    void step_pause(const Input& input);
    bool step_leaving();
    void leave(End end);
    void clear_maps();

    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    FightMoment& moment_;
    FightCast& cast_;
    FightSetup setup_;
    std::function<void()> then_;
    FightCast::Parts parts_;
    State state_ = State::fades_in;
    bool entered_ = false;
    bool leaves_ = false;
    bool quits_ = false;  // to the main menu
    int count_ = 0;
    int sign_ = 0;
    bool pause_begins_ = false;
    std::size_t pauses_ = 0;  // which of two players
    bool pause_ends_ = false;
    std::optional<FightPauseMenu> pause_;
};

class FightStepEnd final : public Screen {
public:
    explicit FightStepEnd(Fight& fight) : fight_(fight) {}
    bool step(const Input&) override {
        fight_.end_step();
        return true;
    }

private:
    Fight& fight_;
};

// After the last blow everything is slow for a while
class SlowEnd final : public Screen {
public:
    explicit SlowEnd(FightMoment& moment) : moment_(moment) {}
    bool step(const Input& input) override;

private:
    FightMoment& moment_;
    int left_ = 240;
};

}  // namespace game
