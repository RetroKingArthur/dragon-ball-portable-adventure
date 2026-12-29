#pragma once
// Begins a level: at once its map, the camera and the first things, then its pictures step by step.
#include "Game/Levels/Level.hpp"
#include "Game/Levels/PlacedThings.hpp"
#include "Game/Screens/Screen.hpp"

namespace game {

// Who plays in the level
class LevelPlayer {
public:
    virtual ~LevelPlayer() = default;
    virtual int level() const = 0;
    virtual int entrance() const = 0;  // the number of the one through which the player comes
    virtual void stand_at(Point entrance) = 0;
    virtual Point place() const = 0;
    // The numbers at the edges of the screen
    virtual void show_status() = 0;
};

class LevelOpening final : public Screen {
public:
    LevelOpening(Level& level, PlacedThings& things, LevelPlayer& player) : level_(level), things_(things), player_(player) {}
    ~LevelOpening() override { level_.set_opening(false); }

    void begin() override;
    bool step(const Input& input) override;

private:
    void put_player_at_entrance();

    Level& level_;
    PlacedThings& things_;
    LevelPlayer& player_;
    int part_ = 0;
};

}  // namespace game
