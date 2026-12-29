#include "Engine/Network/Match/StateChecks.hpp"

namespace engine::network {
namespace {

std::size_t place_of(std::uint32_t step) { return step / StateChecks::distance % 8; }

}  // namespace

void StateChecks::add(StateCheck check, Last& to) { to[place_of(check.step)] = check; }

void StateChecks::add_own(StateCheck check) {
    last_own_ = check;
    add(check, own_);
    compare(check.step);
}

void StateChecks::add_other(StateCheck check) {
    if (check.step == 0 || check.step % distance != 0) return;
    add(check, other_);
    compare(check.step);
}

void StateChecks::compare(std::uint32_t step) {
    const StateCheck& own = own_[place_of(step)];
    const StateCheck& other = other_[place_of(step)];
    if (own.step == step && other.step == step && own.sum != other.sum) differ_ = true;
}

}  // namespace engine::network
