#pragma once
// The points and the time that was left, as small numbers in the corner of the screen with the results.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Screens/Stage.hpp"

#include <span>

namespace game {

class PointsPanel final : public Screen {
public:
    // Points are kept in tens. When enemies were counted instead, the number is shown as it is.
    enum class Counts : std::uint8_t { points, enemies };
    PointsPanel(const ScreenTools& tools, Counts counts);

    void begin() override;
    bool step(const Input& input) override;

private:
    void draw(std::span<const int> digits, int x, int y);

    const ScreenTools& tools_;
    engine::Sprite digit_;
    int points_x_ = 8;
    std::vector<int> points_;
    std::vector<int> time_;
};

}  // namespace game
