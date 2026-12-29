#pragma once
// How the computer fights: what it may do in which situation, and rows of orders that it learned by heart.
#include "Engine/Assets/Formats/Json.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace game {

struct ComputerKnowledge {
    enum class Act : std::uint8_t {
        keep_distance, run_and_strike, strike_when_near, jump_and_strike, strike_after_strike, charge_wave, rush_now_and_then, guard, answer, great_attack, climb_walls, hover_and_charge
    };
    struct Move {
        Act act = Act::keep_distance;
        int steps = 0;
        int first = 0;  // two numbers for the act: distances, times or chances
        int second = 0;
    };
    // One of three by chance, in percent; the third gets the rest
    struct Choice {
        std::array<int, 2> chances{};
        std::array<Move, 3> moves{};
    };
    struct Order {
        int after = 0;  // steps
        std::uint32_t orders = 0;
        bool lets_forward_go = false;
    };
    using Row = std::vector<Order>;
    // Rows for the moment after a blow
    struct Answers {
        int broke_guard = 0;
        int broke_guard_in_air = 0;
        int hit = 0;
        int hit_in_air = 0;
        int hit_storming = 0;
        int landed = 0;
        int was_guarded = 0;  // by the guard of its own body
        int was_guarded_in_air = 0;
    };
    struct Style {
        int weak = 0;  // health
        int very_weak = 0;
        int far = 0;  // distances
        int middle = 0;
        int great_attack_rows = 0;
        std::vector<std::vector<int>> choices;  // by situation, then own health * 3 + that of the other one
        Answers answers;
    };

    explicit ComputerKnowledge(const engine::Json& table);

    std::vector<Choice> choices;
    std::vector<Style> styles;
    std::vector<Row> rows;
    std::vector<std::vector<std::vector<int>>> great_attack_rows;  // by own character and that of the other one
};

}  // namespace game
