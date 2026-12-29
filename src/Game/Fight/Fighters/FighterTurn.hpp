#pragma once
// What happens to a fighter in each step, whatever he does; and his picture.
#include "Game/Fight/FightSetup.hpp"
#include "Game/Fight/Fighters/FighterMoves.hpp"
#include "Game/Fight/SeriesEnd.hpp"

namespace game {

class FighterTurn final : public Screen {
public:
    FighterTurn(const ScreenTools& tools, FighterMoves& moves, Fighter& me);

    // He stands at his place and shows the colours of `one`
    static void place(Fighter& me, int side, const FightSetup::Contestant& one, const FighterSheets& sheets);
    void begin() override;
    bool step(const Input& input) override;

    int side() const { return me_.side; }
    void pose(FightCast::Pose pose);
    void fight();
    void stand_still();  // for a moment after a hit
    void go_on();
    void win();
    void lose();
    // Another one follows in the series: he stays down, or comes back for a last wave
    void end_series(bool stays_down);

private:
    enum class Mode : std::uint8_t { waits, fights, stands_still, has_won, has_lost, is_beaten, comes_back };

    void step_fight();
    void step_stand_still();
    void step_won();
    void step_lost();
    void begin_step();
    void step_move();
    void hit_with_move();
    void step_guard();
    void step_charge();
    void load_charge();
    void show_colours(int step) const;
    void restore_colours() const;

    const ScreenTools& tools_;
    FighterMoves& moves_;
    Fighter& me_;
    SeriesEnd series_end_;
    Mode mode_ = Mode::waits;
    std::array<engine::Colour, 16> colours_{};  // before they flash
};

class FighterFigure final : public Screen {
public:
    FighterFigure(const ScreenTools& tools, const FightData& data, const FighterMoves& moves, Fighter& me) : tools_(tools), data_(data), moves_(moves), me_(me) {}
    bool step(const Input& input) override;
    int side() const { return me_.side; }

private:
    const ScreenTools& tools_;
    const FightData& data_;
    const FighterMoves& moves_;
    Fighter& me_;
};

}  // namespace game
