#include "Game/Player/PlayerView.hpp"

#include <algorithm>

namespace game {
namespace {

// An eighth of the way, at least a pixel
void go_to(std::int16_t& now, int goal) {
    if (now == goal) return;
    const int part = (now - goal) >> 3;
    now = static_cast<std::int16_t>(now - (part != 0 ? part : goal < now ? 1 : -1));
}

}  // namespace

void PlayerView::forget(PlayerState& player) {
    constexpr std::uint32_t is_over = 0x4000;  // of an enemy
    const ThingState* const opponent = around_.find(player.opponent);
    if (opponent == nullptr || !(opponent->flags.gone || (opponent->more_flags & is_over) != 0)) return;
    player.camera_goal = {};
    player.opponent = ThingName::nobody;
}

void PlayerView::follow(PlayerState& player) {
    const auto shifted = [&](Body::Pair place) { return Body::Pair{place.x + player.camera_shift.x * 256, place.y + player.camera_shift.y * 256}; };
    if (player.more().camera_waits) return around_.look_at(shifted(player.before));
    if (const ThingState* const opponent = around_.find(player.opponent); opponent != nullptr) {
        constexpr int beside = 72, above = 36, below = 64;
        player.camera_goal = {static_cast<std::int16_t>(std::clamp((opponent->place.x - player.place.x) >> 9, -beside, beside)),
                              static_cast<std::int16_t>(std::clamp((opponent->place.y - player.place.y) >> 9, -above, below))};
    }
    go_to(player.camera_shift.x, player.camera_goal.x);
    go_to(player.camera_shift.y, player.camera_goal.y);
    const LevelState::Flags& flags = around_.level().flags;
    if (flags.shows_nothing && !flags.scene_shifts_camera) return around_.look_at(player.place);
    around_.wear_off_camera_shift();
    around_.look_at(shifted(player.place));
}

}  // namespace game
