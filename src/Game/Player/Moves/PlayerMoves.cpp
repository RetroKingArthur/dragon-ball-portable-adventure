// Which move answers a button.
#include "Game/Player/Moves/Kinds.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace game {

PlayerMoves::PlayerMoves(Player& player, const engine::Json& table) : player_(player), powers_(player) {
    add("", table["moves"]);
    for (const engine::Json& one : table["characters"].list()) {
        add(one["name"].text() + "/", one["moves"]);
        Answers answers{.all = {}, .wave = one["wave"].text(), .habits = {}};
        for (const engine::Json& answer : one["answers"].list()) answers.all.emplace_back(answer);
        for (const engine::Json& habit : one["habits"].list()) answers.habits.push_back(habit.text());
        answers_.push_back(std::move(answers));
    }
}

PlayerMoves::~PlayerMoves() = default;

std::unique_ptr<PlayerMove> PlayerMoves::make(const MovePlan& plan) {
    for (const auto& kinds : {common_move, wave_move, fighters_move, soldiers_move, blues_move, machines_move, pilafs_move, demons_move})
        if (const MakesMove makes = kinds(plan.kind)) return makes(*this, plan);
    std::abort();
}

void PlayerMoves::add(const std::string& of, const engine::Json& moves) {
    const std::size_t first = moves_.size();
    for (const auto& [name, one] : moves.members()) {
        plans_.push_back(std::make_unique<const MovePlan>(of + name, one));
        moves_.push_back(make(*plans_.back()));
        moves_.back()->goes_on_as(static_cast<std::uint32_t>(moves_.size() - 1));
    }
    for (std::size_t i = first; i < moves_.size(); ++i) {
        const MovePlan& plan = moves_[i]->plan();
        if (plan.goes_on_as.empty()) continue;
        // One of his own, or a common one of the same name
        const auto wanted = [&](const auto& other) { return other.get() != moves_[i].get() && (other->plan().name == of + plan.goes_on_as || other->plan().name == plan.goes_on_as); };
        moves_[i]->goes_on_as(static_cast<std::uint32_t>(std::ranges::find_if(moves_.rbegin(), moves_.rend(), wanted).base() - moves_.begin() - 1));
    }
}

PlayerMove* PlayerMoves::find(const std::string& name) {
    const std::string own = player_.sheet().name + "/" + name;
    PlayerMove* common = nullptr;
    for (const std::unique_ptr<PlayerMove>& move : moves_) {
        if (move->plan().name == own) return move.get();
        if (move->plan().name == name) common = move.get();
    }
    return common;
}

void PlayerMoves::begin(const std::string& name) {
    if (PlayerMove* const move = find(name); move != nullptr) return move->begin();
    if (name == "grab") return player_.start(Act::grab);
    if (name == "special") return player_.start(Act::special);
    if (name == "send_wave") return player_.start(Act::send_wave);
    std::abort();
}

bool PlayerMoves::does(const std::string& name) {
    if (name == "pole") return player_.does(Act::rise_on_pole);
    if (name == "guard_act") return player_.does(Act::guard);
    const PlayerMove* const move = find(name);
    return move != nullptr && player_.doing() == Player::Doing{Act::own, move->number()};
}

bool PlayerMoves::fits(const Answer& answer) {
    constexpr int bends_down = 7;  // before he jumps high, still on the ground
    PlayerState& it = player_.it();
    constexpr std::array<std::uint16_t, 3> keys{key::strike, key::guard, key::jump};
    if (!player_.pressed(keys.at(static_cast<std::size_t>(answer.button)))) return false;
    const std::uint32_t needs = answer.needs != 0 || answer.button != Answer::Button::strike ? answer.needs : PlayerSheet::strikes;
    if (needs != 0 && (it.abilities & needs) == 0) return false;
    if (answer.not_in_small_games && !player_.energy_counts()) return false;
    if (it.energy < answer.energy || (answer.held != 0 && !player_.held(answer.held))) return false;
    const bool in_air = it.flags.falls || (player_.does(Act::high_jump) && it.action != bends_down);
    if ((answer.where == Answer::Where::air && !in_air) || (answer.where == Answer::Where::ground && in_air) || (answer.where == Answer::Where::falling && !it.flags.falls)) return false;
    if ((answer.runs && !it.flags.dashes) || (answer.can_catch && !it.more().can_catch) || (answer.charges && !it.more().charges)) return false;
    if (answer.is_odd && (it.blows_in_air & 1) == 0) return false;
    if (answer.blows && !answer.blows->has(answer.where == Answer::Where::air ? it.blows_in_air : it.blows_on_ground)) return false;
    if ((answer.blows_on_ground && !answer.blows_on_ground->has(it.blows_on_ground)) || (answer.blows_in_air && !answer.blows_in_air->has(it.blows_in_air))) return false;
    if (!answer.doing.empty() && !does(answer.doing)) return false;
    return std::ranges::none_of(answer.not_doing, [&](const std::string& other) { return does(other); });
}

bool PlayerMoves::strike() {
    const std::vector<Answer>& answers = answers_.at(player_.it().character).all;
    const auto answer = std::ranges::find_if(answers, [&](const Answer& one) { return fits(one); });
    if (answer == answers.end() || answer->move == "none") return false;
    if (answer->counts_as) player_.it().blows_in_air = static_cast<std::uint8_t>(*answer->counts_as);
    // With "nothing" he does not begin anything, but the button is used up
    if (answer->move != "nothing") begin(answer->move);
    return true;
}

void PlayerMoves::send_wave() { begin(answers_.at(player_.it().character).wave); }

}  // namespace game
