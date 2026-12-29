#pragma once
// Buyon stands between blocks of ice. Hits wear them down, and after a while they are there again.
#include "Game/Enemies/Enemy.hpp"

namespace game {

class IceBlock final : public Enemy {
public:
    using Enemy::Enemy;
    bool enter() override;

private:
    void recover() override;
    void stand();
    void break_up();
    // It has been away before, and looks a little different
    bool is_new_one() { return it().more().own_28; }
};

// Pieces that fly past the picture again and again until the ice is back
class FlyingIce final : public Helper {
public:
    FlyingIce(Surroundings& around, ThingState* ice, bool other_kind) : Helper(around, ice), other_kind_(other_kind) {}
    bool enter() override;

private:
    struct Piece {
        Body::Pair place;
        int speed = 0;
    };
    void behave() override;
    void draw() override;
    void send(Piece& piece);

    bool other_kind_;
    std::array<Piece, 2> pieces_{};
};

}  // namespace game
