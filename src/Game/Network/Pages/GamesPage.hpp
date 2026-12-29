#pragma once
// The open games that were found, as they come and go.
#include "Game/Network/Pages/ListPage.hpp"

namespace game {

class GamesPage final : public ListPage {
public:
    GamesPage(const ScreenTools& tools, NetworkPlan plan);
    void write(MenuPanel& panel) const override;
    Next step(const Input& input) override;

private:
    Next choose(std::size_t line) override;

    NetworkPlan plan_;
    std::vector<NetworkPlay::FoundGame> games_;
    int shown_seconds_ = 0;  // that are left
};

}  // namespace game
