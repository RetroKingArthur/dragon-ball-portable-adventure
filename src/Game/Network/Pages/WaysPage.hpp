#pragma once
// The first pages: how the other player is reached, and who of the two opens the game.
#include "Game/Network/Pages/ListPage.hpp"

namespace game {

class WaysPage final : public ListPage {
public:
    explicit WaysPage(const ScreenTools& tools);
    Next step(const Input& input) override;

private:
    Next choose(std::size_t line) override;

    std::vector<NetworkPlay::Way> ways_;
};

class RolePage final : public ListPage {
public:
    RolePage(const ScreenTools& tools, NetworkPlay::Way way);

private:
    Next choose(std::size_t line) override;

    NetworkPlay::Way way_;
};

std::string name_of(NetworkPlay::Way way);

}  // namespace game
