#pragma once
// The buttons of the PSP.
#include "Engine/Interfaces/Input.hpp"

namespace platforms::psp {

// Usually the cross jumps, circle and square attack, L guards, R charges, SELECT is the menu, START the pause. L and R with triangle show the speed.
class Pad final : public engine::InputDevice {
public:
    engine::Actions held() override;
    engine::ButtonSign sign_of(engine::Action action) const override;
    engine::ButtonMap* map() override { return &map_; }
    std::optional<int> newly_pressed() override;
    std::string name_of(int button) const override;
    std::optional<int> button_named(std::string_view name) const override;

private:
    static engine::ButtonMap usual();

    engine::ButtonMap map_ = usual();
    unsigned chosen_before_ = ~0u;  // of newly_pressed()
};

}  // namespace platforms::psp
