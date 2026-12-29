#pragma once
// The choice of the fighters by two players, both at the same time, each on his side: who fights and with how much health. When both have finished, the
// first player chooses the stage and the time. It runs in shared steps, see SharedSteps.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Versus/FightOptions.hpp"
#include "Game/Versus/FighterList.hpp"

namespace game {

class FightersOfTwo final : public Screen {
public:
    explicit FightersOfTwo(const ScreenTools& tools);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load, fade_in, choose, begin_fade_out, fade_out, leave };
    enum class Choice : std::uint8_t { fighter, health, finished };
    enum class Goal : std::uint8_t { fight, lobby };

    void load();
    void show_contestants();
    void set_choice(std::size_t side, Choice choice);
    void leave_to(Goal goal);
    void react();
    void react(std::size_t side, const Input& input);
    void choose_fighter(std::size_t side, const Input& input);
    void switch_colours(std::size_t side);
    void fix_colours(std::size_t side, std::size_t fighter_before);
    void accept_fighter(std::size_t side);
    void choose_health(std::size_t side, const Actions& buttons);
    void open_options();
    void choose_options(const Actions& buttons);
    void draw();
    void close();
    void leave();

    const ScreenTools& tools_;
    FighterLooks looks_;
    std::array<UnlockedInFights, 2> unlocked_;
    FighterList list_;
    engine::Fade fade_;
    State state_ = State::load;
    int loaded_ = 0;
    std::array<Choice, 2> choices_{};
    Goal goal_ = Goal::fight;
    std::array<Contestant, 2> contestants_;
    FightRules rules_;
    std::uint32_t panel_tiles_ = 0;
    std::array<std::unique_ptr<Companion>, 2> cards_;
    std::array<std::unique_ptr<Companion>, 2> pictures_;
    std::array<std::unique_ptr<Companion>, 2> health_panels_;
    std::unique_ptr<Companion> options_;
};

}  // namespace game
