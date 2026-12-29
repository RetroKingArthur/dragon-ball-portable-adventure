#include "Game/Player/Moves/PlayerPowers.hpp"

#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Enemies/PilafsMachines/BattleJacketWeapons.hpp"
#include "Game/Enemies/Demons/DevilRays.hpp"
#include "Game/Enemies/RedRibbon/GiantRay.hpp"
#include "Game/Enemies/PilafsMachines/MachineWeapons.hpp"

#include <algorithm>
#include <utility>

namespace game {

template <class Shot, class... Args>
ThingState* PlayerPowers::send(Args&&... args) {
    Surroundings& around = player_.around();
    return around.make(std::make_unique<Shot>(around, player_.it(), std::forward<Args>(args)...));
}

void PlayerPowers::send_beam(bool wide, Body::Pair from, int charge) {
    wide ? send_wide_beam(player_.around(), player_.it(), player_.sheets(), charge) : send_long_beam(player_.around(), player_.it(), player_.sheets(), charge, from);
}
void PlayerPowers::catch_somebody() { begin_grip(player_.around(), player_.it(), player_.sheets(), GripKind::other_grab); }
void PlayerPowers::send_flame(Body::Pair from, int way) {
    constexpr int last_kind = 2;
    send<FlameBall>(FlameBall::Plan{.from = from, .kind = static_cast<FlameBall::Kind>(std::min(way, last_kind)), .strike = 87, .steepest = 96, .speed = 0x600, .flickers = true});
}
void PlayerPowers::grab_with_arm(int charge) { begin_robots_arm(player_.around(), player_.it(), player_.sheets(), charge); }
void PlayerPowers::lift_stone() { begin_robots_bomb(player_.around(), player_.it(), player_.sheets()); }
void PlayerPowers::throw_stone() { send<RoundBomb>(RoundBomb::Plan{.from = {32, 4}, .speed = {0x140, 0}}); }
void PlayerPowers::send_small_rocket(Body::Pair speed) { send<Shell>(Shell::Plan{.from = {4, -24}, .speed = speed}); }
ThingState* PlayerPowers::send_huge_missile() { return send<BigMissile>(Body::Pair{0, -16}, nullptr); }
void PlayerPowers::send_bats_laser(int charge) { send<GiantRay>(charge); }
ThingState* PlayerPowers::send_devils_beam(int charge) { return send<SmallRay>(charge); }
ThingState* PlayerPowers::send_devils_ray() { return send<DevilsRay>(); }
ThingState* PlayerPowers::send_large_shot(int charge) { return send_robots_wave(player_.around(), player_.it(), player_.sheets(), charge); }

}  // namespace game
