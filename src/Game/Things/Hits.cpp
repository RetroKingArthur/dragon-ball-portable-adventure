#include "Game/Things/Hits.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace game {
namespace {

using Box = Touchable::Box;

std::uint16_t length(int value) { return static_cast<std::uint16_t>(value); }

// Whether `striker` does something to `other`. True: it is over with this target.
bool strikes(Touchable& striker, Box with, Touchable& other, Box at) {
    if (&striker == &other || (striker.is_used_up() && other.guards())) return false;
    const auto does = [&] { return striker.power(with).does; };
    const auto nothing_from = [&] { return other.power(at).nothing_from; };
    if ((does() & Touchable::ways & ~nothing_from()) == 0) return false;
    if ((does() & Touchable::strength) < (nothing_from() & Touchable::strength)) return false;
    if ((does() & Touchable::lasts) == 0 || (other.power(at).does & Touchable::can_be_struck_off) != 0) striker.use_up();
    other.touched_by(striker);  // may change what both of them do
    if ((does() & Touchable::stops_shortly) != 0 && (nothing_from() & Touchable::stops_shortly) == 0) striker.stop_shortly();
    return (does() & Touchable::goes_on) == 0;
}

// What lies between the two outer ones of four edges
int middle_of(const std::array<int, 4>& edges, int highest_so_far) {
    std::size_t highest = 0;
    std::size_t lowest = 0;
    for (std::size_t i = 1; i < edges.size(); ++i) {
        if (edges[i] > highest_so_far) {
            highest_so_far = edges[i];
            highest = i;
        }
        if (edges[i] < edges[lowest]) lowest = i;
    }
    std::array<int, 2> inner{};
    std::size_t found = 0;
    for (std::size_t i = 0; i < edges.size() && found < inner.size(); ++i)
        if (i != highest && i != lowest) inner[found++] = edges[i];
    const int half = (inner[0] - inner[1]) >> 1;  // rounds down, so it is one more when the first is the smaller one
    return std::min(inner[0], inner[1]) + std::abs(half);
}

int moved(int middle, engine::Random& random) { return (middle + 4 - random.next() % 8) * parts_of_pixel; }

}  // namespace

void Hits::check() {
    for (Touchable* const striker : strikers_) {
        for (const Box with : {Box::body, Box::strike}) {
            if (!striker->takes_part()) continue;
            const auto reach = striker->box(with);
            if (!reach) continue;
            const Span across{reach->left + 1, length(reach->right - reach->left + 2)};
            const Span down{reach->top, length(reach->bottom - reach->top)};
            for (Touchable*& place : targets_) {
                Touchable* const target = place;
                if (target == nullptr || !target->takes_part() || !striker->takes_part() || striker->is_from(*target)) continue;
                const auto meet = [&](Box at) {
                    const auto box = target->box(at);
                    if (!box || !across.touches({box->left, length(box->right - box->left)}) || !down.touches({box->top, length(box->bottom - box->top)})) return;
                    striker->use(with);
                    target->use(at);
                    strikes(*striker, with, *target, at);
                    if (strikes(*target, at, *striker, with)) place = nullptr;
                };
                meet(Box::body);
                if (!target->takes_part()) continue;
                meet(Box::strike);
                target->finish_check();
            }
        }
        striker->finish_check();
    }
}

int x_between(const Area& one, const Area& other, engine::Random& random) { return moved(middle_of({one.left, one.right, other.left, other.right}, 0), random); }
int y_between(const Area& one, const Area& other, engine::Random& random) { return moved(middle_of({one.top, one.bottom, other.top, other.bottom}, one.top), random); }

}  // namespace game
