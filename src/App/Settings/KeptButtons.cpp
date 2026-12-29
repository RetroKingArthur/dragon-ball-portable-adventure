#include "App/Settings/KeptButtons.hpp"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace program {

std::string KeptButtons::list_of(const engine::InputDevice& device, const std::vector<int>& buttons, Name name) {
    std::string names;
    for (const int button : buttons) names += (names.empty() ? "" : ", ") + (device.*name)(button);
    return names;
}

bool KeptButtons::take() {
    engine::ButtonMap* const map = device_.map();
    if (map == nullptr || std::ranges::all_of(names_, &std::string::empty)) return true;
    std::vector<engine::ButtonMap::Use> uses;
    bool is_known = true;
    for (std::size_t i = 0; i < button_actions.size(); ++i) {
        const engine::Action action = button_actions[i].action;
        if (names_[i].empty()) {
            for (const int button : map->usual_buttons_of(action)) uses.push_back({button, action});
            continue;
        }
        for (std::string_view rest = names_[i]; !rest.empty();) {
            const std::size_t end = std::min(rest.find(','), rest.size());
            std::string_view name = rest.substr(0, end);
            rest.remove_prefix(std::min(end + 1, rest.size()));
            while (name.starts_with(' ')) name.remove_prefix(1);
            while (name.ends_with(' ')) name.remove_suffix(1);
            const std::optional<int> button = device_.button_named(name);
            is_known &= button.has_value();
            if (button) uses.push_back({*button, action});
        }
    }
    if (is_known && map->take(std::move(uses))) return true;
    names_ = {};
    return false;
}

void KeptButtons::keep(const KeepSetting& keep_setting) {
    const engine::ButtonMap* const map = device_.map();
    if (map == nullptr) return;
    for (std::size_t i = 0; i < button_actions.size(); ++i) {
        const std::vector<int> buttons = map->buttons_of(button_actions[i].action);
        const std::string names = buttons == map->usual_buttons_of(button_actions[i].action) ? "" : list_of(device_, buttons, &engine::InputDevice::name_of);
        if (names != std::exchange(names_[i], names)) keep_setting(section_, button_actions[i].name, names);
    }
}

}  // namespace program
