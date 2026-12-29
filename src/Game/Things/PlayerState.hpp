#pragma once
// The numbers of the player's character.
#include "Game/Things/ThingState.hpp"

namespace game {

struct PlayerFlags {
    bool charges : 1;  // a wave
    bool can_catch : 1;  // an enemy is near enough for his follow-up
    bool has_grabbed : 1;
    bool unused_3 : 1;
    bool is_busy : 1;  // no scene can begin now
    bool hides_pole : 1;
    bool camera_waits : 1;  // where he was before
    bool unused_7 : 1;
    bool sends : 1;  // a wave, or does what his character can do instead
    bool gets_stronger : 1;
    bool has_no_buttons : 1;
    bool has_left : 1;  // the level, in this step
    bool rides_cloud : 1;
    bool is_off_cloud : 1;  // jumps from it, and it waits below
    bool unused_14 : 1;
    bool has_cloud : 1;
    bool has_jumped_again : 1;
    bool is_machine : 1;  // flashes when it is hit
    bool is_never_weak : 1;  // others are, while they send a wave
    bool is_hit_again : 1;  // the next hit counts too while he falls
    bool falls_faster : 1;  // than usually, by a hit
    bool leaves_for_good : 1;  // the scene after this level ends the story of this character
    bool cloud_has_no_trail : 1;
    bool cloud_flies_off : 1;
    bool may_fall_out : 1;  // of the level
    bool cloud_is_silent : 1;
    std::uint8_t unused_26 : 6;
};
static_assert(sizeof(PlayerFlags) == 4);

struct PlayerState : ThingState {
    static constexpr int cell = 256;  // of energy
    static constexpr std::uint32_t can_use_pole = 0x8;  // of `abilities`
    static constexpr std::uint32_t can_send_waves = 0x20;
    static constexpr std::uint32_t can_dash_in_air = 0x100;

    std::int16_t action;
    std::int16_t health;
    std::int16_t most_health;
    std::int16_t energy;    // `cell` for each cell
    std::int16_t charging;  // for the next wave
    std::int16_t free_charge;  // as long as `free_charge_time` runs, a wave begins with so much
    std::int16_t invincible_time;
    std::int16_t free_charge_time;
    std::int16_t pushed;  // from outside, wears off
    std::int16_t stun;
    std::int16_t safe_time;
    std::int16_t level;
    std::int16_t level_before;
    std::int16_t seconds_left;  // when he won
    std::int32_t points;
    std::uint32_t abilities;
    std::int8_t entrance;
    std::int8_t cells;  // that he can have
    std::uint8_t character;
    std::uint8_t unused_cb;
    std::uint8_t unknown_cc;
    std::uint8_t stops_for;  // steps, after a hit
    std::int8_t wall_jump_time;
    std::uint8_t wall_jump_button;
    std::uint8_t next_scene;
    std::uint8_t next_scene_then;
    std::uint8_t strike_ups;
    std::uint8_t shake_time;
    std::int8_t charged_cells;
    std::int8_t steps_in_act;  // free for each act
    std::uint8_t blows_on_ground;
    std::uint8_t blows_in_air;
    std::int16_t air_time;
    std::int8_t dash_window;
    std::int8_t crushed_time;
    std::int8_t song;
    std::uint8_t unknown_dd;
    std::uint8_t exit;
    std::uint8_t next_fight;
    std::uint8_t shake_time_2;
    std::uint8_t repeat_time;
    std::uint16_t held;
    std::uint16_t pressed;
    std::uint16_t released;
    std::uint16_t repeated;
    std::uint16_t kept;  // pressed while he stood still after a hit
    std::int16_t speed_before;
    std::int16_t cloud_dip;
    std::int16_t cloud_speed;
    std::int16_t cloud_speed_before;
    std::int32_t cloud_feet;
    std::int32_t cloud_height;
    std::int32_t hit_height;
    Pair16 moved_by;  // the level itself
    Pair16 camera_goal;
    Pair16 camera_shift;
    ThingName held_by;
    ThingName opponent;
    ThingName shield;  // of the metal boss, goes along with him
    std::uint32_t unused_118;

    PlayerFlags& more() { return reinterpret_cast<PlayerFlags&>(more_flags); }
    const PlayerFlags& more() const { return reinterpret_cast<const PlayerFlags&>(more_flags); }
    void add_health(int more) { health = static_cast<std::int16_t>(health + more > most_health ? most_health : health + more); }
    void add_energy(int more) { energy = static_cast<std::int16_t>(energy + more > cells * cell ? cells * cell : energy + more); }
};
static_assert(sizeof(PlayerState) == 0x11c);

}  // namespace game
