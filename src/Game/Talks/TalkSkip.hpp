#pragma once
// Watches whether a talk is skipped. Then it ends the talk, and the player stands where it would have led him.
#include "Game/Player/Player.hpp"

#include <functional>
#include <optional>

namespace game {

class TalkSkip final : public Screen {
public:
    // `end_talk`: the talk goes with everything it has changed
    TalkSkip(Surroundings& around, Player& player, int talk, std::function<void()> end_talk) : around_(around), player_(player), talk_(talk), end_talk_(std::move(end_talk)) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    void place_player();
    void go_on();

    Surroundings& around_;
    Player& player_;
    int talk_;
    std::function<void()> end_talk_;
    int step_ = 0;
};

}  // namespace game
