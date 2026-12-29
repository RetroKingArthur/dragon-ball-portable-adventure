#pragma once
// The small pictures of all fighters, and a cursor for each player. Who has not been found yet is locked.
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Versus/Contestant.hpp"
#include "Game/Versus/UnlockedInFights.hpp"

namespace game {

class FighterList {
public:
    enum class Direction : std::uint8_t { up, down, left, right };

    enum class Cursors : std::uint8_t { one, with_computer, two_players };
    // `unlocked`: for each side. What one of the two has is shown to both, but only he can choose it
    FighterList(const ScreenTools& tools, Cursors cursors, const std::array<UnlockedInFights, 2>& unlocked);

    static constexpr int parts = 2;
    void load(int part);
    void load_colours();
    // A fighter's small picture has the colours that his figure uses
    void load_colours(int palette);

    std::size_t next(std::size_t from, Direction direction, std::size_t side) const;
    void draw(const std::array<Contestant, 2>& contestants);

    std::uint32_t free_tiles() const { return sprites_.place(); }

private:
    bool is_unlocked(std::size_t fighter) const { return unlocked_[0].has(fighter) || unlocked_[1].has(fighter); }

    const ScreenTools& tools_;
    MenuSprites sprites_;
    MenuLayout layout_;
    Cursors kind_;
    std::array<UnlockedInFights, 2> unlocked_;
    std::array<engine::Sprite, FighterLook::count> pictures_;
    engine::Sprite frame_;
    std::array<engine::Sprite, 2> more_frames_;
    std::array<engine::Sprite, 2> cursors_;
};

}  // namespace game
