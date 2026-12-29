#include "Engine/Network/Match/Turns.hpp"

#include <algorithm>

namespace engine::network {

Turns::Turns(int delay) : delay_(std::clamp(delay, 1, most_delay)) {
    for (int i = 0; i < delay_; ++i) make(0);
}

void Turns::lengthen_delay() { delay_ = std::min(delay_ + 1, most_delay); }

void Turns::shorten_delay() { delay_ = std::max(delay_ - 1, 1); }

std::optional<Turns::Both> Turns::take(Buttons held) {
    notice(held);
    if (received_ == step_ || count_on_the_way() + 2 > most_on_the_way) return std::nullopt;
    // After the delay has become shorter there is one more than needed: then what was pressed waits for the next step
    const std::uint32_t wanted = step_ + static_cast<std::uint32_t>(delay_);
    if (made_ <= wanted) {
        make(pressed_);
        pressed_ = 0;
    }
    // After it has become longer: the same buttons for one more step
    if (made_ <= wanted) make(held);
    const Both both{own_[step_ % room], other_[step_ % room]};
    ++step_;
    return both;
}

void Turns::has_arrived(std::uint32_t next_wanted) {
    if (next_wanted > arrived_ && next_wanted <= made_) arrived_ = next_wanted;
}

void Turns::receive(std::uint32_t first, std::span<const Buttons> buttons) {
    for (const Buttons one : buttons)
        if (first++ == received_ && received_ - step_ < room) other_[received_++ % room] = one;
}

}  // namespace engine::network
