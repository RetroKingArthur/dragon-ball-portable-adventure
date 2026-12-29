#pragma once
// The things in a level with their numbers, by their names.
#include "Game/Levels/LevelMap.hpp"
#include "Game/Things/PlacedState.hpp"

#include <array>
#include <memory>
#include <optional>
#include <unordered_map>

namespace game {

class Thing;
struct Parts;

class ThingStore {
public:
    explicit ThingStore(Parts& parts) : parts_(parts) {}

    void forget_all();

    // Takes its place among everything that runs. Nobody if there is none for it, or if it does not come. `entry`: of a placed thing
    ThingName start(std::unique_ptr<Thing> thing, std::uint32_t entry = 0);
    // For RunningScreens: it has gone. Somebody may still ask for it, and gets what it was in the end
    void has_ended(const Thing& thing);

    ThingState& at(ThingName name);
    PlacedState& placed(ThingName name);
    ThingName name_of(const ThingState& thing) const;
    static constexpr ThingName name_of_player() { return ThingName{0x10000}; }
    // The thing itself, nullptr if there is none any more
    Thing* running(ThingName name) const;

    // An entry of a level's list, or of those that the game makes itself
    ThingPlace place(std::uint32_t entry) const;
    std::uint32_t entry_in_level(int number) const;

    // Something that comes while the game runs. There are places for 64
    static constexpr std::size_t most_made = 64;
    ThingName make(const ThingPlace& what);
    void give_place_back(std::uint32_t entry);
    void forget_made() { taken_ = {}; }
    void forget_all_made() {
        forget_made();
        made_ = {};
    }

private:
    struct Stored {
        PlacedState state{};
        Thing* thing = nullptr;  // nullptr: it has ended
        bool is_placed = false;
        int number = 0;  // never used twice
    };

    ThingName new_name();
    std::optional<std::size_t> number_of_made(std::uint32_t entry) const;

    Parts& parts_;
    std::unordered_map<ThingName, Stored> all_;
    std::unordered_map<const ThingState*, ThingName> names_;
    std::uint32_t last_name_ = 0;
    int last_number_ = 0;
    std::array<ThingPlace, most_made> made_{};
    std::array<std::uint32_t, 2> taken_{};  // a bit for each
};

}  // namespace game
