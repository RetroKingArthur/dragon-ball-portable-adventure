#pragma once
// The fights of two: who and what takes part in them, from the beginning to the end.
#include "Engine/Core/Maths/Checksum.hpp"
#include "Engine/Core/Timing/TaskList.hpp"
#include "Engine/Renderer/Colours/Palettes.hpp"
#include "Game/Fight/Fight.hpp"
#include "Game/Fight/FightData.hpp"
#include "Game/Fight/Fighters/Fighter.hpp"
#include "Game/Fight/Fighters/FighterMoves.hpp"

#include <array>
#include <functional>
#include <memory>

namespace game {

struct Parts;
class FightMovement;
class FighterTurn;
class PlayerPilot;

class FightRun final : private FightCast, private FightSight {
public:
    explicit FightRun(game::Parts& parts);

    // For the start of the game
    void forget();
    void load_words(const engine::Assets& assets) { data_.load_words(assets); }  // the assets speak another language
    void load_songs(const engine::Json& music) { data_.load_songs(music); }

    // The one that is set in the saved game. `then` follows when it is over; nothing: the same as after the last one
    void start_story(std::function<void()> then = nullptr);
    void start_versus(std::function<void()> then);
    // Of two players on two machines
    void start_match(int own_side, std::function<void()> then);
    void start_survival();
    // What both machines have to have in common
    void add_to(engine::Checksum& state) const;

private:
    // The last one, also after its end
    struct State {
        FightSetup setup;
        FightMoment moment;
        TwoFighters two;
        // Whoever takes part
        engine::TaskId task = engine::TaskId::none;
        std::array<engine::TaskId, 2> turns{};
        std::array<engine::TaskId, 2> figures{};
        engine::TaskId pilot = engine::TaskId::none;
        engine::TaskId bars = engine::TaskId::none;
        engine::TaskId camera = engine::TaskId::none;
        engine::TaskId effects = engine::TaskId::none;
        engine::TaskId beams = engine::TaskId::none;
        engine::TaskId boxes = engine::TaskId::none;
        engine::TaskId movement = engine::TaskId::none;
    };

    // FightCast
    FightCast::Parts enter(const FightSetup& setup) override;
    void leave() override;
    void pose(int side, Pose pose) override;
    bool busy(int side) const override;
    void begin() override;
    void win(int side) override;
    void lose(int side) override;
    void revive(int side) override;
    void end_series() override;
    void stop_hits() override;
    void stand_still() override;
    void go_on() override;
    void begin_pause() override;
    bool pause_is_wanted() const override;
    void end_pause() override;
    // FightSight
    FighterSight fighter(int side) const override;
    bool stopped() const override;
    int slowness() const override;
    int hits(int side) const override;
    bool paused() const override;

    const FightSight& sight() const { return *this; }
    void start(const FightSetup& setup, std::function<void()> then);
    void go_on_with_survival();
    template <class Part>
    engine::TaskId start_part(Part*& part, std::unique_ptr<Part> one);
    void create_fighter(int side, const FightSetup::Contestant& one);
    void create_pilots();
    void create_boxes();
    void create_bars();
    FighterTurn& turn(int side) const { return *turns_[static_cast<std::size_t>(side)]; }

    game::Parts& parts_;
    FightData data_;
    State now_;
    std::function<void()> next_;
    // Whoever runs now; they end together
    Fight* course_ = nullptr;
    FightCamera* camera_ = nullptr;
    FightBeams* beams_ = nullptr;
    FightEffects* effects_ = nullptr;
    FightBars* bars_ = nullptr;
    FightBoxes* boxes_ = nullptr;
    FightMovement* movement_ = nullptr;
    std::array<FighterTurn*, 2> turns_{};
    PlayerPilot* pilot_ = nullptr;
    PlayerPilot* second_pilot_ = nullptr;  // of the other player
    FighterMoves moves_;
};

}  // namespace game
