#pragma once
// The three best results of a small game.
#include "Engine/Assets/Formats/Json.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace game {

using Best = std::array<int, 3>;

// Those that are saved. When there are none, the first ones of the game are saved.
template <class Number>
void load_records(std::array<Number, 3>& saved, const engine::Json& first_ones, Best& best) {
    if (saved[0] == 0)
        for (std::size_t i = 0; i < best.size(); ++i) saved[i] = static_cast<Number>(first_ones.list().at(i).whole());
    std::ranges::copy(saved, best.begin());
}

template <class Number>
void store_records(const Best& best, std::array<Number, 3>& saved) {
    std::ranges::transform(best, saved.begin(), [](int number) { return static_cast<Number>(number); });
}

// Returns the place of the new result, 1 to 3, or 0 if it is not good enough. As good as an old one is enough to come before it.
inline int enter(Best& best, int result) {
    const auto place = std::ranges::find_if(best, [&](int number) { return number <= result; });
    if (place == best.end()) return 0;
    std::move_backward(place, best.end() - 1, best.end());
    *place = result;
    return static_cast<int>(place - best.begin()) + 1;
}

}  // namespace game
