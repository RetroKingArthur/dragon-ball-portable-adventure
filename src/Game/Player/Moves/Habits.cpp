// What some characters do besides while they stand, walk or jump.
#include "Game/Player/Moves/PlayerMove.hpp"
#include "Game/Things/Hits.hpp"

#include <algorithm>
#include <string_view>

namespace game {
namespace {

bool is_one_of(PlayerMoment moment, std::initializer_list<PlayerMoment> some) { return std::ranges::find(some, moment) != some.end(); }

// Whoever touches him is hit
void strike(Player& player, int number) {
    constexpr auto box = ThingState::strike_box;
    player.hit_plainly_with(number);
    player.it().extra_power[box] = static_cast<std::int16_t>(player.it().extra_power[box] >> 1);
}

void follow(std::string_view habit, Player& player, PlayerMoment moment) {
    constexpr auto box = ThingState::strike_box;
    PlayerState& it = player.it();
    if (habit == "strikes_while_standing" && moment == PlayerMoment::stands) player.hit_plainly_with(0);
    if (habit == "is_hidden_while_jumping") {
        if (is_one_of(moment, {PlayerMoment::jumps, PlayerMoment::jumps_high})) {
            player.be_safe();
            it.flags.repeats = false;
        }
        if (moment == PlayerMoment::rises && it.flags.ended) it.flags.hidden = true;
        if (moment == PlayerMoment::falls) player.be_touchable();
    }
    if (habit == "strikes_while_jumping" && is_one_of(moment, {PlayerMoment::jumps, PlayerMoment::jumps_high, PlayerMoment::falls})) {
        constexpr int whirl = 61;
        strike(player, whirl);
        if (moment == PlayerMoment::jumps_high) return;
        it.does[box] |= Touchable::stops_shortly;
        it.flags.dashes = true;
        if (moment == PlayerMoment::jumps) ++it.blows_in_air;
    }
    if (habit == "bites_while_jumping" && is_one_of(moment, {PlayerMoment::jumps, PlayerMoment::falls})) {
        constexpr int bite = 75;
        strike(player, bite);
        it.does[box] |= Touchable::stops_shortly;
        ++it.blows_in_air;
        if (moment == PlayerMoment::falls) it.flags.has_struck = true;
    }
    if (habit == "stands_between_steps" && moment == PlayerMoment::walks && ((it.age >= 0xe0 && it.age <= 0x180) || it.age >= 0x260)) it.speed.x = 0;
    if (habit == "shakes_level_walking" && moment == PlayerMoment::stops_walking) player.shake(2);
    if (habit == "shakes_level_running" && moment == PlayerMoment::steps_hard) player.shake(1);
    if (habit == "jumps_for_new_blows" && moment == PlayerMoment::jumps) it.blows_in_air = it.blows_on_ground = 0;
    if (habit == "is_seen_when_jumping" && is_one_of(moment, {PlayerMoment::jumps, PlayerMoment::jumps_high, PlayerMoment::falls})) {
        it.flags.hidden = false;
        player.be_touchable();
    }
    if (habit == "stops_look_when_jumping" && moment == PlayerMoment::jumps) it.flags.repeats = false;
}

}  // namespace

void PlayerMoves::at(PlayerMoment moment) {
    for (const std::string& habit : answers_.at(player_.it().character).habits) follow(habit, player_, moment);
}

bool PlayerMoves::slides_when_landing() {
    if (std::ranges::find(answers_.at(player_.it().character).habits, "slides_when_landing") == answers_.at(player_.it().character).habits.end()) return false;
    begin("slide");
    return true;
}

}  // namespace game
