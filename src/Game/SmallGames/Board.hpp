#pragma once
// The sprites of a result and of the list of the best, with their places.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Screens/Stage.hpp"

#include <map>
#include <string>
#include <vector>

namespace game {

class Board {
public:
    Board(const ScreenTools& tools, const engine::Json& table) : tools_(tools), layout_(table) {}
    ~Board() { clear(); }
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    // Takes room for the sprite with this name; those with the same name one after the other
    void add(const std::string& name, bool keeps_colours = false);
    engine::Sprite& sprite(const std::string& name, int number = 0) { return sprites_.at(name).at(static_cast<std::size_t>(number)); }

    void animate(const std::string& name, int number = 0, int steps = 1);
    // Another picture of the same animation
    void set(const std::string& name, int number, int variant, int steps = 1);
    int shown(const std::string& name, int number = 0) { return sprite(name, number).animation.variant; }
    void show(const std::string& name, int number = 0) { tools_.sprites.show(sprite(name, number)); }
    void show_at(const std::string& name, int x, int y);
    // The line under a row of the list
    void show_line(int x, int y, int width);

    // Gives the room back, in the order in which it was taken
    void clear();

private:
    const ScreenTools& tools_;
    MenuLayout layout_;
    std::map<std::string, std::vector<engine::Sprite>> sprites_;
    std::vector<std::uint32_t> places_;
};

}  // namespace game
