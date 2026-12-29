#pragma once
// What goes with the player as things of their own: lights, boxes that catch somebody, the cloud, what he sends.
#include "Game/Player/PlayerSheet.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Thing.hpp"

namespace game {

class PlayerHelper : public Helper {
public:
    // In each step: right after him, after those, among all others, after these, after those too, or after everybody
    enum class Turn : std::uint8_t { next, then, among_others, after_others, after_these, last };
    virtual Turn turn() const = 0;
    virtual int more_pictures() const { return 0; }  // besides its own

    PlayerHelper(Surroundings& around, PlayerState& player, const PlayerSheets& sheets) : Helper(around, &player), sheets_(sheets) {}

protected:
    // The player who has made it
    PlayerState& player() { return static_cast<PlayerState&>(*owner()); }
    // Of him who plays now, he may have changed
    const PlayerSheet& sheet() { return sheets_.of(around_.player().character); }

    static constexpr int usual_tiles = 30;
    static constexpr int light_colours = 2;  // the palette
    static std::uint32_t tile(int number) { return ThingSprite::first_tile + static_cast<std::uint32_t>(number) * 32; }
    enum class Has : std::uint8_t { picture, only_boxes };
    // Tiles from `first` on are always there for him
    void take_picture(int first, engine::AnimationName animation, int palette = light_colours, Has has = Has::picture, int in_order = 9);
    void vanish_unseen();

    const PlayerSheets& sheets_;
};

// What the cloud leaves behind
class CloudTrail final : public Helper {
public:
    CloudTrail(Surroundings& around, ThingState& cloud) : Helper(around, &cloud) {}
    bool enter() override;

private:
    void behave() override;
    void draw() override;
    std::array<int, 7> heights_{};
};

void begin_cloud(Surroundings& around, PlayerState& player, const PlayerSheets& sheets);
// Boxes that catch somebody: what he runs into, for a throw, and for the blow after others
enum class GripKind : std::uint8_t { grab, other_grab, follow_up };
// The round robot's arm with its flames. `charge`: 0 to 3, it burns once more each time
void begin_robots_arm(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge);
// What the round robot holds before it throws it
void begin_robots_bomb(Surroundings& around, PlayerState& player, const PlayerSheets& sheets);
void begin_grip(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, GripKind kind);
void begin_pole(Surroundings& around, PlayerState& player, const PlayerSheets& sheets);
// A picture in front of him, see PlayerSheet::covers
void begin_cover(Surroundings& around, PlayerState& player, const PlayerSheets& sheets);
// What he sends. `charge`: 0 to 3
void send_wave(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge);
ThingState* send_robots_wave(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge);
void send_wide_beam(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge);
void send_long_beam(Surroundings& around, PlayerState& player, const PlayerSheets& sheets, int charge, Body::Pair from);
void begin_charge_light(Surroundings& around, PlayerState& player, const PlayerSheets& sheets);

}  // namespace game
