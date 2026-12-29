#pragma once
// Requests to mix, handed to somebody who works beside the game: another processor, or a thread. One side asks and fetches, the other one works; nobody locks anything.
// The queue has to lie in memory that both see as it was written, past every cache.
#include "Engine/Audio/Mixing/Mixing.hpp"

#include <array>
#include <atomic>
#include <cstdint>
#include <span>

namespace engine::sound {

class MixQueue {
public:
    static constexpr std::uint32_t slots = 16;
    static constexpr std::size_t most_pairs = 512;

    // Everything asked for so far is forgotten. Only while the other side stands still.
    void clear();

    // For the game. False: no room, or more samples than a slot can take
    bool ask(const MixRequest& request);
    std::uint32_t asked() const { return asked_.load(std::memory_order_relaxed); }  // how many since clear()
    std::uint32_t done() const { return done_.load(std::memory_order_acquire); }
    // The samples of the next one that is done and was not fetched yet; empty: there is none. They stay until fetched() is called.
    std::span<const std::int16_t> next() const;
    void fetched();

    // For the one who works
    struct alignas(64) Desk {  // his own memory
        MixRequest request;
        alignas(64) std::array<int, 2 * most_pairs> sum;
        alignas(64) std::array<std::int16_t, 2 * most_pairs> samples;
    };
    bool work(Desk& desk);  // false: there is nothing to do
    // To wait for the next one without the queue: there is something to do as soon as this differs from done()
    const std::atomic<std::uint32_t>& news() const { return asked_; }

private:
    struct alignas(64) Slot {
        MixRequest request;
        std::array<std::int16_t, 2 * most_pairs> samples;
    };

    std::atomic<std::uint32_t> asked_ = 0;
    std::atomic<std::uint32_t> done_ = 0;
    std::atomic<std::uint32_t> fetched_ = 0;
    std::array<Slot, slots> slots_{};
};

}  // namespace engine::sound
