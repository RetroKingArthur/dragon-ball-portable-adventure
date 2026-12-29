#pragma once
// The address of the other player: with a cross and two buttons, or typed on a keyboard.
#include "Game/Network/AddressEntry.hpp"
#include "Game/Network/Pages/NetworkPage.hpp"

namespace game {

class AddressPage final : public NetworkPage {
public:
    AddressPage(const ScreenTools& tools, NetworkPlan plan) : NetworkPage(tools), plan_(plan), address_(network_.last_address()) {
        network_.typed();  // whatever was typed before was not meant for this
    }

    void write(MenuPanel& panel) const override;
    MenuPlace ball() const override;
    Next step(const Input& input) override;

private:
    bool add(char letter);  // with its sound
    bool take_typed();
    bool move(const Input& input);
    Next join();

    NetworkPlan plan_;
    AddressEntry address_;
    int column_ = 0;
    int row_ = 0;
    bool is_unfinished_ = false;  // and JOIN was chosen
};

}  // namespace game
