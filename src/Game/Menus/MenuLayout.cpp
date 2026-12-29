#include "Game/Menus/MenuLayout.hpp"

namespace game {

SpriteLook read_sprite_look(const engine::Json& entry) {
    const auto number = [&](const char* name) { return entry[name].whole(); };
    return {{static_cast<std::uint16_t>(number("animation")), static_cast<std::uint8_t>(number("variant"))}, number("palette"), number("order"), number("tiles")};
}

MenuLayout::MenuLayout(const engine::Json& file) {
    for (const auto& [name, group] : file["sprites"].members())
        for (const engine::Json& entry : group.list()) sprites_[name].push_back(read_sprite_look(entry));
    for (const auto& [name, group] : file["places"].members())
        for (const engine::Json& place : group.list()) places_[name].push_back({place.list().at(0).whole(), place.list().at(1).whole()});
    for (const auto& [name, group] : file["colours"].members()) colours_[name] = engine::read_colours(group);
}

}  // namespace game
