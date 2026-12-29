#include "Game/Fight/Pilots/ComputerKnowledge.hpp"

#include "Game/Fight/Pilots/Orders.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <string_view>

namespace game {
namespace {

constexpr std::array<std::string_view, 12> act_names{"keep_distance", "run_and_strike",    "strike_when_near", "jump_and_strike", "strike_after_strike", "charge_wave",
                                                     "rush_now_and_then", "guard", "answer", "great_attack",    "climb_walls",         "hover_and_charge"};

ComputerKnowledge::Act act_of(const std::string& name) {
    const auto found = std::ranges::find(act_names, name);
    if (found == act_names.end()) throw std::runtime_error("the computer knows no " + name);
    return static_cast<ComputerKnowledge::Act>(found - act_names.begin());
}

std::uint32_t order_of(const std::string& name) {
    struct Name {
        std::string_view name;
        std::uint32_t bit;
    };
    static constexpr std::array names{Name{"forward", order::forward},         Name{"strike", order::strike},       Name{"strike_forward", order::strike_forward},
                                      Name{"strike_back", order::strike_back}, Name{"strike_up", order::strike_up}, Name{"strike_down", order::strike_down}};
    const auto found = std::ranges::find(names, name, &Name::name);
    if (found == names.end()) throw std::runtime_error("no order " + name);
    return found->bit;
}

std::vector<int> numbers_of(const engine::Json& list) {
    std::vector<int> numbers;
    for (const engine::Json& one : list.list()) numbers.push_back(one.whole());
    return numbers;
}

std::vector<std::vector<int>> grid_of(const engine::Json& list) {
    std::vector<std::vector<int>> grid;
    for (const engine::Json& one : list.list()) grid.push_back(numbers_of(one));
    return grid;
}

ComputerKnowledge::Choice choice_of(const engine::Json& one) {
    ComputerKnowledge::Choice choice;
    for (std::size_t i = 0; i < choice.chances.size(); ++i) choice.chances[i] = one["chances"].list().at(i).whole();
    for (std::size_t i = 0; i < choice.moves.size(); ++i) {
        const engine::Json& move = one["moves"].list().at(i);
        choice.moves[i] = {act_of(move["act"].text()), move["steps"].whole(), move["first"].whole(), move["second"].whole()};
    }
    return choice;
}

ComputerKnowledge::Style style_of(const engine::Json& one) {
    const engine::Json& rows = one["rows"];
    return {.weak = one["weak"].whole(),
            .very_weak = one["very_weak"].whole(),
            .far = one["far"].whole(),
            .middle = one["middle"].whole(),
            .great_attack_rows = one["great_attack_rows"].whole(),
            .choices = grid_of(one["choices"]),
            .answers = {.broke_guard = rows["broke_guard"].whole(),
                        .broke_guard_in_air = rows["broke_guard_in_air"].whole(),
                        .hit = rows["hit"].whole(),
                        .hit_in_air = rows["hit_in_air"].whole(),
                        .hit_storming = rows["hit_storming"].whole(),
                        .landed = rows["landed"].whole(),
                        .was_guarded = rows["was_guarded"].whole(),
                        .was_guarded_in_air = rows["was_guarded_in_air"].whole()}};
}

ComputerKnowledge::Row row_of(const engine::Json& list) {
    ComputerKnowledge::Row row;
    for (const engine::Json& one : list.list()) {
        ComputerKnowledge::Order& order = row.emplace_back();
        order.after = one["after"].whole();
        for (const engine::Json& name : one["orders"].list()) {
            if (name.text() == "let_forward_go")
                order.lets_forward_go = true;
            else
                order.orders |= order_of(name.text());
        }
    }
    return row;
}

}  // namespace

ComputerKnowledge::ComputerKnowledge(const engine::Json& table) {
    for (const engine::Json& one : table["choices"].list()) choices.push_back(choice_of(one));
    for (const engine::Json& one : table["styles"].list()) styles.push_back(style_of(one));
    for (const engine::Json& one : table["rows"].list()) rows.push_back(row_of(one));
    for (const engine::Json& one : table["great_attack_rows"].list()) great_attack_rows.push_back(grid_of(one));
}

}  // namespace game
