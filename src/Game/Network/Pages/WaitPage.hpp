#pragma once
// Something goes on that takes its time: the way opens, a host waits for his guest, a guest for his place.
#include "Game/Network/Pages/NetworkPage.hpp"

namespace game {

class WaitPage final : public NetworkPage {
public:
    WaitPage(const ScreenTools& tools, NetworkPlan plan) : NetworkPage(tools), plan_(plan), shown_(network_.state()) {}

    void write(MenuPanel& panel) const override;
    MenuPlace ball() const override { return ball_below; }
    Next step(const Input& input) override;

private:
    void write_addresses(MenuPanel& panel) const;

    NetworkPlan plan_;
    NetworkPlay::State shown_;
    NetworkPlay::PublicAddress shown_address_;
    int shown_seconds_ = 0;  // that are left
};

// Opens the way as planned and waits
std::unique_ptr<NetworkPage> open_network(const ScreenTools& tools, NetworkPlan plan);

}  // namespace game
