#pragma once
// The moving picture behind the title and the menus: a level without anybody in it.
#include "Game/Levels/BandedSky.hpp"
#include "Game/Levels/PlacedThings.hpp"
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Screens/Stage.hpp"

#include <vector>

namespace game {

// The levels behind the title and the menus. They come again and again, so they are read only once, when the program starts.
class MenuLevels {
public:
    explicit MenuLevels(const engine::Assets& assets);
    const LevelMap& map(int number) const;

private:
    std::vector<LevelMap> maps_;
};

class MovingBackground final : public Screen {
public:
    MovingBackground(const ScreenTools& tools, const MenuLevels& levels, Level& level, PlacedThings& things, Scenery scenery);
    ~MovingBackground() override;
    bool step(const Input& input) override;

private:
    // False as long as something is left to do
    bool load();
    void finish();
    void move();

    const ScreenTools& tools_;
    const MenuLevels& levels_;
    Level& level_;
    PlacedThings& things_;
    Scenery scenery_;
    int number_;
    BandedSky sky_;
    int loading_ = 0;
    bool ready_ = false;
    int time_ = 0;
};

}  // namespace game
