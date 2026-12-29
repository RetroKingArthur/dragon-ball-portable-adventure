#include "Game/Player/PlayerControl.hpp"

#include "Engine/Assets/Formats/Json.hpp"
#include "Game/Parts.hpp"
#include "Game/Player/Acts/Arrival.hpp"

#include <algorithm>
#include <array>

namespace game {

PlayerControl::PlayerControl(Parts& parts) : parts_(parts), sheets_(parts.assets.table("player")), player_(parts.world, sheets_), moves_(player_, parts.assets.table("player")) {
    using enum Act;
    const auto give = [this](PlayerPart& part, std::initializer_list<Act> acts) {
        for (const Act act : acts) parts_of_him_.of.at(static_cast<std::size_t>(act)) = &part;
    };
    give(ground_, {stand, hover, guard, ride_cloud, walk, run, skid, dash, hop_back, rush});
    give(air_, {jump, high_jump, fall, jump_off_wall, rise_on_pole, dash_in_air});
    give(attacks_, {grab, swing_round, special, throw_himself, send_wave});
    give(pains_, {hurt, thrown, burn, freeze, dizzy, stunned, held});
    give(scenes_, {enter, watch_scene, pose});
    give(gains_, {get_healthier, get_more_energy, get_stronger});
    parts_of_him_.character = &moves_;
    parts_of_him_.pains = &pains_;
    player_.know(parts_of_him_);
    player_.give(parts.player_state());
}

void PlayerControl::enter_level() {
    constexpr int before_others = 0x1000;
    task_ = parts_.tasks.add(*this, before_others);
    arrive(player_);
}

void PlayerControl::step(engine::TaskId) { player_.step(parts_.input()); }

bool PlayerControl::is_on_foot() const {
    constexpr std::array on_foot{Act::stand, Act::walk, Act::run, Act::dash, Act::skid};
    return std::ranges::find(on_foot, player_.doing().act) != on_foot.end();
}

}  // namespace game
