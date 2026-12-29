#pragma once
// The keyboard, through SDL.
#include "Engine/Interfaces/Input.hpp"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace platforms::sdl {

// Arrows, and usually X jump, Z attack, A guard, S charge, Backspace menu, Enter pause.
class Keyboard final : public engine::InputDevice {
public:
    engine::Actions held() override;
    bool asks_for_other_size() override;
    engine::ButtonSign sign_of(engine::Action action) const override;
    engine::ButtonMap* map() override { return &map_; }
    std::optional<int> newly_pressed() override;
    std::string name_of(int key) const override;  // as on an American keyboard, whichever it is
    std::string label_of(int key) const override;
    std::optional<int> button_named(std::string_view name) const override;

    std::string typed() override { return std::exchange(typed_, {}); }
    // A key went down, with SDL's numbers; also when it repeats itself
    void take_key(std::uint32_t key, bool with_shift);

    // Whether somebody has pressed a key to play with since the last call
    bool was_used();

private:
    static engine::ButtonMap usual();

    engine::ButtonMap map_ = usual();
    std::vector<bool> seen_;           // of was_used()
    std::vector<bool> chosen_before_;  // of newly_pressed()
    bool size_key_before_ = false;
    std::string typed_;
};

}  // namespace platforms::sdl
