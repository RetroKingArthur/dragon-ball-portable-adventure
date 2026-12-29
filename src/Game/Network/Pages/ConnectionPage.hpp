#pragma once
// Which of the networks that the machine knows it shall use.
#include "Game/Network/Pages/ListPage.hpp"

namespace game {

class ConnectionPage final : public ListPage {
public:
    ConnectionPage(const ScreenTools& tools, NetworkPlay::Way way);

private:
    Next choose(std::size_t line) override;

    NetworkPlay::Way way_;
};

}  // namespace game
