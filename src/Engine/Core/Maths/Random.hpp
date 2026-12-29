#pragma once
#include <cstdint>

namespace engine {

// Always the same numbers after the same start
class Random {
public:
    explicit Random(std::uint32_t& state) : state_(state) {}

    void start(std::uint32_t state) { state_ = state; }

    // 0 to 65535
    int next() {
        state_ = state_ * 0x196225 + 0x3c6ef35f;
        return static_cast<int>(state_ >> 16);
    }

    // 0 to `count` - 1, `count` is a power of two
    int next_below(int count) { return next() & (count - 1); }
    // The same with any count: the rest of the whole state
    int next_rest(int count) {
        next();
        return static_cast<int>(state_ % static_cast<std::uint32_t>(count));
    }

private:
    std::uint32_t& state_;
};

}  // namespace engine
