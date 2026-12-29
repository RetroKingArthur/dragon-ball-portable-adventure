#pragma once
// What a menu is made of: its sprites, places and colours, each with a name. It comes from the converted data, one file for each menu.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"

#include <map>

namespace game {

struct SpriteLook {
    engine::AnimationName animation;
    int palette = 0;
    int order = 0;
    int tiles = 0;  // how many it needs
};

SpriteLook read_sprite_look(const engine::Json& entry);

struct MenuPlace {
    int x = 0;
    int y = 0;
};

class MenuLayout {
public:
    MenuLayout(const engine::Assets& assets, const std::string& menu) : MenuLayout(assets.table("menus/" + menu)) {}
    explicit MenuLayout(const engine::Json& table);

    // `number`: several can have the same name
    const SpriteLook& sprite(const std::string& name, int number = 0) const { return find(sprites_, name, number); }
    MenuPlace place(const std::string& name, int number = 0) const { return find(places_, name, number); }
    const std::vector<engine::Colour>& colours(const std::string& name) const { return colours_.at(name); }

private:
    template <class T>
    using Groups = std::map<std::string, std::vector<T>>;

    template <class T>
    static const T& find(const Groups<T>& groups, const std::string& name, int number) {
        return groups.at(name).at(static_cast<std::size_t>(number));
    }

    Groups<SpriteLook> sprites_;
    Groups<MenuPlace> places_;
    Groups<engine::Colour> colours_;
};

}  // namespace game
