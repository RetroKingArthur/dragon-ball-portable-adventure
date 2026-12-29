#include "Game/Network/SharedSteps.hpp"

namespace game {
namespace {

// Whoever sent them: only buttons that exist, and none of a cross that are opposite to each other
engine::Buttons::Bits possible(engine::Buttons::Bits held) {
    constexpr unsigned all = (1u << static_cast<unsigned>(Action::count)) - 1;
    Actions actions = Actions::of(static_cast<std::uint16_t>(held & all));
    for (const auto& [one, other] : {std::pair{Action::left, Action::right}, std::pair{Action::up, Action::down}}) {
        if (!actions.has(one) || !actions.has(other)) continue;
        actions.set(one, false);
        actions.set(other, false);
    }
    return actions.bits();
}

}  // namespace

void SharedSteps::begin() {
    match_ = network_->match().value_or(NetworkPlay::Match{});
    buttons_ = {};
    steps_ = 0;
    waited_ = 0;
    random_.start(match_.seed);
    is_on_ = true;
}

void SharedSteps::end() {
    is_on_ = false;
    network_->end_match();
}

void SharedSteps::forget() {
    is_on_ = false;
    network_->leave();
}

bool SharedSteps::step(engine::Buttons::Bits held) {
    const auto both = network_->take_turn(held);
    if (!both) {
        ++waited_;
        return false;
    }
    waited_ = 0;
    ++steps_;
    for (std::size_t side = 0; side < buttons_.size(); ++side) buttons_[side].step(possible((*both)[side]));
    return true;
}

Input SharedSteps::input(std::size_t side) const {
    const engine::Buttons& from = buttons_[side];
    return {Actions::of(from.held()), Actions::of(from.pressed()), Actions::of(from.repeated()), Actions::of(from.released())};
}

}  // namespace game
