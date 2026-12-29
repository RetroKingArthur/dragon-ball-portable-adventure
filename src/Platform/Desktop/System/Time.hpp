#pragma once
// The clock of the computer.
#include "Engine/Interfaces/Time.hpp"

#include <cstdint>

namespace platforms::desktop {

class SystemClock final : public engine::Clock {
public:
    void wait_for_step(double steps_per_second) override;
    std::uint64_t microseconds() const override;

private:
    std::uint64_t next_ = 0;  // nanoseconds
};

}  // namespace platforms::desktop
