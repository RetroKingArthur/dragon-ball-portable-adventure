#pragma once
// Why there is no other player any more, or why he could not be reached.
#include "Game/Network/Pages/NetworkPage.hpp"

namespace game {

class MessagePage final : public NetworkPage {
public:
    explicit MessagePage(const ScreenTools& tools);

    void write(MenuPanel& panel) const override;
    MenuPlace ball() const override { return ball_below; }
    Next step(const Input& input) override;

private:
    std::array<std::string, 2> lines_;
};

}  // namespace game
