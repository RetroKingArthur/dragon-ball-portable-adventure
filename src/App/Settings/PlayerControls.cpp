#include "App/Settings/PlayerControls.hpp"

#include <algorithm>
#include <optional>
#include <utility>

namespace program {
namespace {

constexpr int count = static_cast<int>(input_uses.size());

int place_of(engine::InputUse use) { return static_cast<int>(std::ranges::find(input_uses, use, &InputUseName::use) - input_uses.begin()); }

}  // namespace

PlayerControls::PlayerControls(engine::InputDevice& buttons, const Options& options, KeepSetting keep_setting)
    : buttons_(buttons), keep_setting_(std::move(keep_setting)), kept_use_(options.input_use) {
    kept_.emplace_back(choice_ == nullptr ? buttons_ : choice_->keyboard(), "buttons", options.buttons);
    if (choice_ != nullptr) kept_.emplace_back(choice_->controller(), "controller_buttons", options.controller_buttons);
}

bool PlayerControls::take_kept() {
    if (choice_ != nullptr) choice_->set_use(kept_use_);
    bool all_fit = true;
    for (KeptButtons& kept : kept_) all_fit &= kept.take();
    return all_fit;
}

game::PlayerChoices::Devices PlayerControls::devices() const {
    if (choice_ == nullptr) return {};
    const bool is_controller = choice_->use() == engine::InputUse::controller;
    return {.can_be_chosen = choice_->has_controller(),
            .chosen = is_controller ? choice_->name_of_controller() : input_uses[static_cast<std::size_t>(place_of(choice_->use()))].in_menu,
            .uses_controller = choice_->uses_controller()};
}

void PlayerControls::change_device(int by) {
    if (choice_ != nullptr) choice_->set_use(input_uses[static_cast<std::size_t>((place_of(choice_->use()) + by + count) % count)].use);
}

void PlayerControls::keep_device() {
    if (choice_ == nullptr || choice_->use() == std::exchange(kept_use_, choice_->use())) return;
    keep_setting_("controls", "device", std::string(input_uses[static_cast<std::size_t>(place_of(kept_use_))].name));
}

bool PlayerControls::take_button_for(engine::Action action) {
    const std::optional<int> button = buttons_.newly_pressed();
    if (button) buttons_.map()->give(action, *button);
    return button.has_value();
}

void PlayerControls::keep_buttons() {
    for (KeptButtons& kept : kept_) kept.keep(keep_setting_);
}

}  // namespace program
