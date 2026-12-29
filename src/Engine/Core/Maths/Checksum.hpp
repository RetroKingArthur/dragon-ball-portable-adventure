#pragma once
#include <cstdint>

namespace engine {

// One number for many, to find out whether two machines have the same. The same on every machine
class Checksum {
public:
    void add(std::uint32_t value) {
        constexpr std::uint32_t prime = 16777619;
        for (int shift = 0; shift < 32; shift += 8) sum_ = (sum_ ^ (value >> shift & 255)) * prime;
    }
    void add(int value) { add(static_cast<std::uint32_t>(value)); }
    std::uint32_t sum() const { return sum_; }

private:
    std::uint32_t sum_ = 2166136261;
};

}  // namespace engine
