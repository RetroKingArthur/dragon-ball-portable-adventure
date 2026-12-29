#pragma once
// One of the two who fight.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Fight/Fighters/FighterSheet.hpp"

#include <array>
#include <cstdint>

namespace game {

// What the boxes have found out in one step. The numbers are also in the game's data.
namespace found {
inline constexpr std::uint32_t blow_was_weaker = 0x1;
inline constexpr std::uint32_t guard_was_hit = 0x2;  // the body's own, without guarding
inline constexpr std::uint32_t is_hit = 0x4;
inline constexpr std::uint32_t ways_to_fall = 0x78;  // the same bits as those of a box
inline constexpr std::uint32_t blow_is_over = 0x80;
inline constexpr std::uint32_t has_hit = 0x100;
inline constexpr std::uint32_t blow_goes_on = 0x400;
inline constexpr std::uint32_t guards = 0x800;
inline constexpr std::uint32_t breaks_guard = 0x1000;
inline constexpr std::uint32_t is_caught = 0x2000;
inline constexpr std::uint32_t meets_blow = 0x4000;
inline constexpr std::uint32_t both_reach = 0x8000;
inline constexpr std::uint32_t is_caught_second = 0x10000;
inline constexpr std::uint32_t is_caught_third = 0x20000;
inline constexpr std::uint32_t is_near = 0x40000;
inline constexpr std::uint32_t guards_beam = 0x80000;
}  // namespace found

// What he has touched
namespace touch {
inline constexpr std::uint32_t floor = 1;
inline constexpr std::uint32_t wall = 2;
inline constexpr std::uint32_t edge_of_view = 4;
inline constexpr std::uint32_t near_edge_of_view = 16;
}  // namespace touch

namespace act {
// What a fighter does. The numbers are also in the data; most have the number with which they begin.
enum : int {
    stand = 0, walk_forward = 1, walk_back = 2, dash_forward = 3, dash_back = 4, brake = 5,
    crouch = 6, jump = 7, fall = 8, crouch_low = 9, jump_high = 10, jump_far = 12, jump_again = 17, cling = 18, leave_wall = 19, leave_wall_high = 20, hover = 22,
    guard = 23, be_struck = 24, be_struck_in_air = 25, crumple = 26, fly_up = 27, fly_away = 28, be_slammed = 29, hit_wall = 30, lie = 31, drop_from_wall = 32, come_to = 33, get_up = 34,
    strike = 35, fail = 36, strike_in_air = 37, fail_in_air = 38, hold_out = 39, hold_out_in_air = 40, end_blow = 41, end_blow_in_air = 42,
    pose = 43, be_beaten = 48, lie_beaten = 49, storm = 50, fire_wave = 51, do_great_attack = 52,
    be_gripped = 53, be_dashed_down = 54, appear_behind = 55, vanish = 57, be_held = 58, be_drained = 59, be_caught = 60, wait = 56, end_storm = 61
};
}  // namespace act

struct Fighter {
    int side = 0;
    int character = 0;
    int colours = 0;  // which of his
    int state = 0;    // see act
    bool looks_right = false;
    bool in_air = false;
    bool has_no_body = false;
    bool moves_by_itself = false;  // neither speeds nor edges change his place
    int weight = 0;

    int health = 0;
    int guard = 0;         // 16 is all
    int energy = 0;        // for great attacks, 256 for one
    int energy_cells = 0;  // so many have room
    int charge = 0;        // for a wave, 256 for one level
    int flash = 0;         // of the bar of energy; 0: none
    bool attacks = false;  // his blow or beam can hit in this step
    int power = 0;         // of his blow; what is left of it after a hit
    int counter = 0;       // for the state
    int shake = 0;
    int shake_left = 0;
    std::uint32_t found = 0;
    std::uint32_t touched = 0;
    std::uint32_t orders = 0;  // see orders.hpp

    int x = 0;  // in 1/256 pixels
    int y = 0;
    int speed_x = 0;
    int speed_y = 0;
    int change_x = 0;  // of the speed in each step
    int change_y = 0;
    int screen_x = 0;
    int screen_y = 0;

    engine::Sprite sprite;
    std::array<engine::SpriteBox, 2> boxes{};
    const Speeds* speeds = nullptr;  // those that he has begun with

    bool is_busy = false;        // with a pose, or falling down after the end
    bool is_over = false;        // the fight, for him
    bool jumped_again = false;   // or hovered, in this jump
    bool is_hovering = false;    // a blow in the air goes back to it
    bool climbs_up = false;      // from the wall
    bool drops_down = false;
    bool moves_when_still = false;  // the behaviour goes on although both stand still after a hit
    // The frame of the move that belongs to the picture
    const FighterSheet::Moves* moves = nullptr;
    std::size_t frame = 0;
    engine::AnimationName shown;  // the picture; when the sprite has another one, its move begins
    int frame_left = 0;           // in 1/256 steps
    std::uint32_t remembered = 0;  // orders for the end of the blow
    int guard_wait = 0;          // until the guard comes back; below zero: it does
    int guard_time = 0;
    int row_left = 0;            // steps in which the next blow still belongs to the row
    std::array<int, 8> row_steps{};  // by FighterSheet::Row: the next blow
    bool blow_goes_through = false;  // it can hit in each step
    int wave_level = 0;          // 0 to 3
    int part = 0;                // of a wave or a great attack
    int angle = 0;               // of a wave
    int aim = 0;
    int from_x = 0;              // vanishing: here and there
    int from_y = 0;
    int to_x = 0;
    int to_y = 0;
    int age = 0;

    void begin(const Speeds& with) {
        speeds = &with;
        speed_x = with.x;
        speed_y = with.y;
        counter = with.counter;
        change_x = with.change_x;
        change_y = with.change_y;
    }
    // The limits hold, but he does not move yet
    void wait_with(const Speeds& with) {
        speeds = &with;
        speed_x = speed_y = counter = change_x = change_y = 0;
    }
    void show(int animation, int variant) { sprite.animation = {static_cast<std::uint16_t>(animation), static_cast<std::uint8_t>(variant)}; }
    void show(int variant) { sprite.animation.variant = static_cast<std::uint8_t>(variant); }
    void begin_animation_anew() { sprite.running.variant = 0xff; }
    void turn(bool to_the_right) {
        looks_right = to_the_right;
        sprite.mirrored = !to_the_right;
    }
    int direction() const { return looks_right ? 1 : -1; }
    // Nothing before his first move
    const MoveFrame* move() const { return moves == nullptr ? nullptr : &moves->frames.at(frame); }
    bool wants(std::uint32_t orders_) const { return (orders & orders_) != 0; }
    bool has(std::uint32_t what) const { return (found & what) != 0; }
    bool on_floor() const { return (touched & touch::floor) != 0; }
};

using TwoFighters = std::array<Fighter, 2>;

}  // namespace game
