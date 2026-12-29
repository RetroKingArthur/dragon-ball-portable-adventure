#pragma once
// What a player has found and can choose for a fight.
#include <cstddef>
#include <cstdint>

namespace game {

struct Unlocks;

struct UnlockedInFights {
    static constexpr std::uint8_t from_the_start = 3;  // the first two

    std::uint8_t fighters = from_the_start;  // one bit for each place in the list
    bool stages = false;

    bool has(std::size_t fighter) const { return (fighters >> fighter & 1) != 0; }
};

UnlockedInFights unlocked_in_fights(const Unlocks& unlocks);

}  // namespace game
