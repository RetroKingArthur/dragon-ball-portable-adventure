#pragma once
// The player in the levels, with everything that belongs to him, and what others do with him.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/Player/Acts/AirMoves.hpp"
#include "Game/Player/Acts/Attacks.hpp"
#include "Game/Player/Acts/Gains.hpp"
#include "Game/Player/Acts/GroundMoves.hpp"
#include "Game/Player/Acts/Pains.hpp"
#include "Game/Player/Acts/PlayerScenes.hpp"
#include "Game/Player/Moves/PlayerMove.hpp"
#include "Game/Player/Player.hpp"

namespace game {

struct Parts;

class PlayerControl final : private engine::Worker {
public:
    explicit PlayerControl(Parts& parts);

    // For the start of the game
    void reset() { player_.set_doing({}); }
    // He takes his place among everything that runs
    void enter_level();

    Player& player() { return player_; }

    // By this grip. `times`: see PlayerPains::hold
    bool hold(const ThingState& grip, const std::vector<int>& times) { return pains_.hold(grip, times); }
    bool is_dizzy() const { return player_.does(Act::dizzy); }
    bool is_on_foot() const;
    // False if he is busy
    bool leave(int entrance, bool at_once) { return scenes_.leave(entrance, at_once); }
    void cheer_if_done() { scenes_.cheer_if_done(); }
    void call_cloud() { scenes_.call_cloud(); }
    void leave_cloud() { scenes_.leave_cloud(); }
    void make_stronger(PlacedKind by) { gains_.find(by); }

private:
    void step(engine::TaskId task) override;
    void end(engine::TaskId) override { task_ = engine::TaskId::none; }

    Parts& parts_;
    const PlayerSheets sheets_;
    Player player_;
    PlayerGroundMoves ground_{player_};
    PlayerAirMoves air_{player_};
    PlayerAttacks attacks_{player_};
    PlayerPains pains_{player_};
    PlayerScenes scenes_{player_};
    PlayerGains gains_{player_};
    PlayerMoves moves_;
    PlayerParts parts_of_him_;
    engine::TaskId task_ = engine::TaskId::none;
};

}  // namespace game
