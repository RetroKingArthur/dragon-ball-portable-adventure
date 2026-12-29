#pragma once
// The choice of the fighters. Against the computer: for both sides who fights and with how much health, then the stage and the time. For one fight after
// the other: only who fights.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Versus/FightOptions.hpp"
#include "Game/Versus/FighterList.hpp"

namespace game {

class FighterChoice final : public Screen {
public:
    enum class Mode : std::uint8_t { versus = 0, survival = 2 };  // the numbers are kept in the saved game's choice

    FighterChoice(const ScreenTools& tools, Mode mode);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { load, fade_in, choose, begin_fade_out, fade_out, leave };
    enum class Choice : std::uint8_t { first_fighter, first_health, second_fighter, second_health, options };
    enum class Goal : std::uint8_t { fight, menu };

    void load();
    void show_contestants();
    void go_to(Choice choice);
    void leave_to(Goal goal);
    void react(const Input& input);
    void choose_fighter(std::size_t side, const Input& input);
    bool switch_colours(std::size_t side, const Input& input);
    void fix_colours(std::size_t side, std::size_t fighter_before);
    void accept_fighter(std::size_t side);
    void cancel_fighter(std::size_t side);
    void choose_health(std::size_t side, const Actions& buttons);
    void open_options();
    void choose_options(const Actions& buttons);
    void change_option(int by);
    void draw();
    void close();
    void leave();

    const ScreenTools& tools_;
    Mode mode_;
    FighterLooks looks_;
    UnlockedInFights unlocked_;
    FighterList list_;
    engine::Fade fade_;
    State state_ = State::load;
    int loaded_ = 0;
    Choice choice_ = Choice::first_fighter;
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
