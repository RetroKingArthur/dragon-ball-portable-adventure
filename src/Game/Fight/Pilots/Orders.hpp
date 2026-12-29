#pragma once
// What a player or the computer wants from a fighter in one step, whatever is pressed for it. The numbers are also in the data.
#include <cstdint>

namespace game::order {

inline constexpr std::uint32_t up = 0x1;
inline constexpr std::uint32_t down = 0x2;
inline constexpr std::uint32_t forward = 0x4;  // towards the other one
inline constexpr std::uint32_t back = 0x8;
inline constexpr std::uint32_t dash_forward = 0x10;
inline constexpr std::uint32_t dash_back = 0x20;
inline constexpr std::uint32_t strike = 0x40;
inline constexpr std::uint32_t strike_forward = 0x80;  // together with `strike`, as the next three
inline constexpr std::uint32_t strike_back = 0x100;
inline constexpr std::uint32_t strike_up = 0x200;
inline constexpr std::uint32_t strike_down = 0x400;
inline constexpr std::uint32_t jump = 0x800;
inline constexpr std::uint32_t keep_jumping = 0x1000;
inline constexpr std::uint32_t jump_after_up = 0x2000;
inline constexpr std::uint32_t charge = 0x4000;
inline constexpr std::uint32_t let_go = 0x8000;  // of the charge
inline constexpr std::uint32_t begin_charge = 0x10000;
inline constexpr std::uint32_t begin_up = 0x20000;
inline constexpr std::uint32_t great_attack = 0x40000;
inline constexpr std::uint32_t guard = 0x80000;
inline constexpr std::uint32_t all = 0xfffff;

}  // namespace game::order
