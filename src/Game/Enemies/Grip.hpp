#pragma once
// The hands of somebody who catches the player. Seen by nobody; where they meet him the player is held.
#include "Game/Things/Thing.hpp"

#include <optional>
#include <utility>
#include <vector>

namespace game {

struct PlacedState;

class Grip final : public Helper {
public:
    // The steps of the one whose hands they are
    // The variants of a picture, one after the other
    struct Pictures {
        int first = 0;
        int last = 0;
    };
    struct Plan {
        const char* looks;  // one for the time when they do nothing, then one for each step from `reaches` + 1 on
        int reaches;
        int last;
        std::vector<int> times;  // of the player's pain, see Surroundings::hold_player
        bool follows_age = false;  // he may have begun before they have met him, and the first of the times is shorter by that
        std::optional<Pictures> shown_by = {};  // they go with these pictures of his, and they try only once
    };
    Grip(Surroundings& around, ThingState& who, Plan plan) : Helper(around, &who), plan_(std::move(plan)) {}
    bool enter() override;
    void hit_by(ThingState& other) override;

private:
    void behave() override;
    void close();
    void hold(const PlacedState& who);
    Plan plan_;
};

}  // namespace game
