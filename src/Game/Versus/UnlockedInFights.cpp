#include "Game/Versus/UnlockedInFights.hpp"

#include "Game/Saving/Save.hpp"

#include <array>

namespace game {

UnlockedInFights unlocked_in_fights(const Unlocks& unlocks) {
    constexpr std::uint8_t stages_are_there = 8;  // of Unlocks::menu
    constexpr std::size_t first = 2;
    constexpr std::array<int, 6> things{36, 38, 37, 39, 40, 41};  // in the collection
    UnlockedInFights unlocked{.stages = (unlocks.menu & stages_are_there) != 0};
    for (std::size_t i = 0; i < things.size(); ++i)
        if (Unlocks::has(unlocks.stored, things[i])) unlocked.fighters |= static_cast<std::uint8_t>(1 << (first + i));
    return unlocked;
}

}  // namespace game
