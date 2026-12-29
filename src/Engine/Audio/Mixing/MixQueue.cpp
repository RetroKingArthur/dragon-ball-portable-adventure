#include "Engine/Audio/Mixing/MixQueue.hpp"

#include <algorithm>

namespace engine::sound {
namespace {

// Only what is filled: this memory is slow
void copy(const MixRequest& from, MixRequest& to) {
    to.pairs = from.pairs;
    to.square_count = from.square_count;
    to.recording_count = from.recording_count;
    std::copy_n(from.squares.begin(), from.square_count, to.squares.begin());
    std::copy_n(from.recordings.begin(), from.recording_count, to.recordings.begin());
}

}  // namespace

void MixQueue::clear() {
    asked_.store(0, std::memory_order_relaxed);
    done_.store(0, std::memory_order_relaxed);
    fetched_.store(0, std::memory_order_release);
}

bool MixQueue::ask(const MixRequest& request) {
    if (request.pairs == 0) return true;
    const std::uint32_t number = asked_.load(std::memory_order_relaxed);
    if (request.pairs > most_pairs || number - fetched_.load(std::memory_order_acquire) == slots) return false;
    copy(request, slots_[number % slots].request);
    asked_.store(number + 1, std::memory_order_release);
    return true;
}

std::span<const std::int16_t> MixQueue::next() const {
    const std::uint32_t number = fetched_.load(std::memory_order_relaxed);
    if (done_.load(std::memory_order_acquire) == number) return {};
    const Slot& slot = slots_[number % slots];
    return std::span(slot.samples).first(2 * slot.request.pairs);
}

void MixQueue::fetched() { fetched_.store(fetched_.load(std::memory_order_relaxed) + 1, std::memory_order_release); }

bool MixQueue::work(Desk& desk) {
    const std::uint32_t number = done_.load(std::memory_order_relaxed);
    if (asked_.load(std::memory_order_acquire) == number) return false;
    Slot& slot = slots_[number % slots];
    copy(slot.request, desk.request);
    mix(desk.request, desk.sum, desk.samples);
    std::copy_n(desk.samples.begin(), 2 * desk.request.pairs, slot.samples.begin());
    done_.store(number + 1, std::memory_order_release);
    return true;
}

}  // namespace engine::sound
