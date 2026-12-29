#pragma once
// Before a match: who the two are, how good the connection is, and who is ready.
#include "Game/Network/Pages/NetworkPage.hpp"

namespace game {

class LobbyPage final : public NetworkPage {
public:
    explicit LobbyPage(const ScreenTools& tools) : NetworkPage(tools), shown_(network_.lobby()) {}

    void write(MenuPanel& panel) const override;
    MenuPlace ball() const override;
    Next step(const Input& input) override;

private:
    Next leave() const;

    NetworkPlay::Lobby shown_;
    int since_delay_ = 0;  // steps since its number has changed
    bool at_leave_ = false;
};

}  // namespace game
