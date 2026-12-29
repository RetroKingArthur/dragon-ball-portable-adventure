#pragma once
// Goes along with who is made of metal, and takes the hits at his front.
#include "Game/Things/Thing.hpp"

namespace game {

class MetalShell final : public Helper {
public:
    enum class Kind : std::uint8_t { whole, front };
    MetalShell(Surroundings& around, ThingState& who, Kind kind) : Helper(around, &who), kind_(kind) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    static bool is_player(const ThingState& who) { return who.kind == ThingState::Kind::player; }
    Kind kind_;
};

}  // namespace game
